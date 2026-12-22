"""GAZ-AA (the Red Army's 1.5 t lorry; SovietTruck in the game) and ZIS-5 (3 t). Run: tools/assets/blender tools/assets/allies/trucks_su.py [ZIS5]

GAZ-AA: length 5.335, width 2.04, height 1.97, wheelbase 3.44; tyres 6.50-20 (0.86 across)       en.wikipedia (GAZ-AA)
ZIS-5: length 6.06, width 2.235, height 2.16 at the cab, wheelbase 3.81; tyres 34 x 7 (0.90)    en.wikipedia (ZIS-5)
shape: photographs there (a GAZ-AA of the war with angular mudguards, one of the thirties with rounded ones, a ZIS-5 of 1933); tyre sizes from memory
guessed: heights of bonnet and bed (+-5 cm), load
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import wheels; from fit import *; from wheeled import *; from soviet import paint; import mats, sheet

SPEC = {'SovietTruck': dict(L=(-2.70, 2.635), xf=1.93, xr=-1.51, r=.43, tw=.165, yf=.71, yr=.72, bonnet=(2.22, 1.28, .27, .50, .62, 1.27, 1.34), cab=(1.28, .30, .66, .70, 1.34, 1.90), bed=(-2.70, .22, 1.02, 1.03, .46), dual=True),
        'ZIS5': dict(L=(-2.98, 3.08), xf=2.18, xr=-1.63, r=.455, tw=.19, yf=.78, yr=.84, bonnet=(2.62, 1.48, .30, .55, .68, 1.38, 1.44), cab=(1.48, .42, .72, .74, 1.44, 2.06), bed=(-2.98, .32, 1.115, 1.13, .50), dual=True)}


def make(kind='SovietTruck'):
    kind = kind if kind in SPEC else 'SovietTruck'; s = SPEC[kind]; zis = kind == 'ZIS5'
    M = Model(kind, mats.common({'paint': paint(mud_top=.75, dust=.6)}))
    m = M.part('hull'); xf, xr, r, tw = s['xf'], s['xr'], s['r'], s['tw']
    chassis(m, s['L'][0] + .25, s['L'][1] - .25, .66, [(xf, r), (xr, r)], 1.4)
    bonnet(m, *s['bonnet']); cx0, cx1, cw, cb, cs, cr = s['cab']
    cab(m, cx0, cx1, cw, cb, cs, cr, roof='paint')
    b0, b1, bw, bz, bh = s['bed']; bed(m, b0, b1, bw, bz, bh, 3, posts=4)
    for x in (b0 + .5, (b0 + b1) / 2, b1 - .4): m.box(x - .05, x + .05, -bw + .1, bw - .1, bz - .20, bz - .09)
    m.mark('body')
    with m.both():
        yo = s['yf'] + tw / 2 + .06; yi = yo - .30
        arch(m, xf, r + .03, r + .09, yi, yo, 5 if not zis else 0, 148, 6, .05, [(xf - .62, r + .20), (xf - .80, .55)])
        m.box(cx1 - .05, xf - .74, cw - .02, yo, .50, .54)             # running board
        with m.fine(): m.tube([(xr + .5, bw - .1, bz - .1), (xr + .5, bw - .1, .75)], .012, 4)
        m.box(xr - .60, xr - .57, s['yr'] - .17, s['yr'] + .20, .52, bz - .09)      # mud flap
    headlamp(m, s['bonnet'][0] + .06, .42, 1.02 if not zis else 1.08, .105 if not zis else .10); headlamp(m, s['bonnet'][0] + .06, -.42, 1.02 if not zis else 1.08, .105 if not zis else .10)
    with m.fine(): m.tube([(s['bonnet'][0] + .0, -.62, .92), (s['bonnet'][0] + .02, 0, 1.0), (s['bonnet'][0] + .0, .62, .92)], .016, 5)
    with m.core(1): m.box(s['L'][1] - .06, s['L'][1], -.80, .80, .56, .66)
    for y in (.36, -.36): m.box(s['L'][1] - .32, s['L'][1] - .04, y - .03, y + .03, .57, .65)
    with m.fine(): m.tube([(s['L'][1] - .30, 0, .58), (s['L'][1] + .02, 0, .52), (s['L'][1] + .04, 0, .40), (s['L'][1] + .04, .10, .40)], .012, 4)      # starting handle
    with m.at((s['L'][0] + .22, 0, .66)): hook(m, 1.2)
    with m.at((xr - .55, 0, .78)):                                 # spare wheel under the bed's end
        with m.of('rubber'): m.lathe([(.38, -.08), (.42, -.04), (.42, .04), (.38, .08), (.22, .08)], 14, caps=False)
        m.disc(.22, .02, 10)
    pipe(m, [(.4, -.30, .52), (-1.0, -.32, .50), (-2.2, -.34, .52)], .03, 6)
    with m.at(((b0 + b1) / 2, 0, 0)):                                     # fuel tank or tool box under the bed
        m.box(.30, .95, .52, .90, .60, .88)
    # a load: benches for the section, some boxes, kit
    if not zis:
        for sgn in (1, -1):
            with m.of('wood'): m.box(b0 + .10, b1 - .10, *sorted((sgn * (bw - .06), sgn * (bw - .36))), bz + .36, bz + .40)
        crates(m, b1 - .40, 0, bz, [(0, .16, .55, .34, .30, 4), (-.05, -.22, .50, .30, .24, -6)]); tarp(m, b1 - .16, 0, 1.4, .10, 'y', z=bz)
    else:
        crates(m, b1 - .55, 0, bz, [(0, .55, .80, .55, .45, 2), (.05, -.10, .75, .50, .40, -3), (0, -.70, .80, .50, .45, 1), (-.85, .60, .70, .50, .35, 5), (-.90, -.55, .80, .55, .42, -2)])
        with m.at((b0 + .85, 0, bz)):
            sheet_over(m, -.60, .62, -.85, .85, .55, seed=2)
    rope(m, [(b0 + .3, bw + .02, bz + .1), (b0 + .55, bw + .03, bz - .12), (b0 + .85, bw + .02, bz + .1)], .012, mat='canvas')
    m.mark('fittings')
    wheels(M, lambda q: tyre(q, r, tw, .60, 16, disc='deep' if not zis else 'dish'), [(1, xf, r)], s['yf'])
    wheels(M, lambda q: tyre(q, r, tw, .60, 16, dual=True, disc='deep'), [(2, xr, r)], s['yr'])
    M.place('exhaust', (-2.2, -.34, .52), turn=math.pi); M.place('hitch', (b0 - .08, 0, .66), turn=math.pi); M.place('smoke', (1.7, 0, 1.4)); M.place('seat_driver', ((cx0 + cx1) / 2, .33, 1.05)); M.place('seat_2', ((cx0 + cx1) / 2, -.33, 1.05))
    n = 3
    for sgn in (1, -1) if not zis else ():
        for i in range(6): M.place(f'seat_{n}', (b1 - .35 - i * (b1 - b0 - .5) / 6, sgn * (bw - .20), bz + .40), turn=-sgn * math.pi / 2); n += 1
    M.most = {('hull', 1): 1700, ('hull', 2): 460, ('hull', 3): 74}
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 5.6)
