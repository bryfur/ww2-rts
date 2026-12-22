"""Guns on the shore: CoastGun, a gun of 10 to 15 cm behind a shield in an open pit of concrete, as Bofors delivered to Hel in 1935; CoastGunHeavy, one of 21 to 28 cm on an older open mount. shore.py NAME [--look]
The origin is the pivot on the ground, x is where the gun points at rest. src/navy/layer/hulls.cpp sets one for each gun of a battery and turns them.
memory of photographs of Hel (battery 31) and of Oscarsborg; measures of the pits guessed, +-1 m; one shape for guns of all countries"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from yard import *
import mats

SPEC = dict(CoastGun=dict(R=5.2, wall=1.05, L=7.4, cal=.152, r=2.0, h=2.35), CoastGunHeavy=dict(R=8.0, wall=1.5, L=10.6, cal=.28, r=3.1, h=2.9))


def make(name='CoastGun'):
    q = SPEC[name]; R, w, L, r, h = q['R'], q['wall'], q['L'], q['r'], q['h']
    M = Model(name, sea.common((.40, .42, .36), (.40, .42, .36), extra={'concrete': mats.plain('concrete', (.50, .49, .45), .9, vary=.45, dust=.2), 'bank': mats.plain('bank', (.33, .37, .20), .95, vary=.6, dust=.2)}))
    m = M.part('hull')
    with m.of('bank'), m.core(3): m.lathe([(R + 4.2, -.35), (R + 1.9, w * .62), (R + .8, w * .92)], 18, caps=False)            # earth thrown up against it
    with m.of('concrete'), m.core(3): m.lathe([(R + .8, w * .92), (R + .7, w), (R, w), (R, .05), (0, .05)], 18, caps=False)
    with m.of('dark'), m.core(1):                                             # niches for ready ammunition
        for a in (2.2, 2.8, 3.5, 4.1):
            with m.at((0, 0, 0), rz=math.degrees(a)): m.poly([(R - .12, .55, .15), (R - .12, -.55, .15), (R - .12, -.55, w * .75), (R - .12, .55, w * .75)])
    with m.of('steel'), m.core(1):
        for a in (2.3, 2.45, 2.6, 3.65, 3.8):
            with m.at(((R - .9) * math.cos(a), (R - .9) * math.sin(a), .05)): m.lathe([(q['cal'] * .5, 0), (q['cal'] * .5, .45), (0, .72)], 6)
    with m.of('concrete'), m.core(1):
        for i in range(3): m.box(-R - .8 - .3 * i, -R + .15, -.6, .6, 0, w - .32 * (i + 1) + .02)
    with m.of('steel'), m.core(1): m.lathe([(r * .75, .05), (r * .75, .35), (r * .5, .5)], 12)
    t = M.part('turret', (0, 0, .5), 'hull', arc=[-175, 175]); hz = .5 + h * .58
    with t.core(2):                                                            # a shield open behind, its front in three planes
        p = [(-r * .55, r * .92), (r * .35, r), (r * 1.05, r * .42), (r * 1.05, -r * .42), (r * .35, -r), (-r * .55, -r * .92)]; lo = [(x, y, .85) for x, y in p]; hi = [(x * .82 - .05, y * .78, .5 + h) for x, y in p]
        for a, b, c, d in zip(lo, lo[1:], hi[1:], hi): t.poly([a, d, c, b]); t.poly([(e * .97 - .03, f * .96, g) for e, f, g in (a, b, c, d)])
        t.poly(hi[::-1]); t.poly([(e, f, g - .04) for e, f, g in hi])
    with t.of('steel'), t.core(1): t.box(-r * .7, r * .45, -r * .30, r * .30, .5, hz - .35); t.box(-r * 1.25, -r * .5, -r * .5, r * .5, .55, .68)
    o = (r * .35, 0, hz); g = M.part('gun', o, 'turret', arc=[-5, 45]); b = M.part('barrel', o, 'gun', recoil=.7)
    with g.at(o), g.of('steel'), g.core(2): g.box(-r * .9, .5, -.32, .32, -.34, .30); g.lathe([(q['cal'] * 2.3, .4), (q['cal'] * 2.1, L * .2)], 9, 'x')
    with b.at(o):
        c = q['cal']
        with b.core(2): b.lathe([(c * 1.6, -r * .6), (c * 1.5, L * .3), (c * 1.05, L * .6), (c * .82, L * .97), (c * .95, L)], 9, 'x', caps=False)
        with b.of('dark'), b.core(1): b.lathe([(c * .95, L), (c * .5, L), (0, L - .05)], 9, 'x', caps=False)
    M.place('muzzle', (o[0] + L, 0, hz), 'barrel'); M.kind = 'ship'; M.flags = {'aside': 1}
    M.FAR = {1: {'hull': 420, 'turret': 90, 'gun': 40, 'barrel': 36}, 2: {'hull': 130}, 3: {'hull': 60}}; M.ground = True; return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True); n = [a for a in sheet.args() if a and a[0] != '-'][0]; done(make(n), 20.0, 512)
