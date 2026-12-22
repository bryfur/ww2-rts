"""T-37A and T-38, small amphibious tanks. Run: tools/assets/blender tools/assets/allies/t37.py [T38]

T-37A: length 3.75, width 2.00, height 1.82, track 0.20 with 90 links; T-38: 3.78, 2.33, 1.63, track 0.22      onwar.com
places of everything: measured on the four-view drawings by S. Zaloga and J. Grandsen shown there
guessed: small fittings, stowage
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit import *; from gear import *; from fit import *; from soviet import *; import mats, sheet

SPEC = {
    'T37': dict(w=.78, yt=.895, tw=.20, wheels=[.72, .14, -.32, -.90], sprocket=(1.36, .60, .24), idler=(-1.38, .47, .19), rollers=[(.42, .73), (-.62, .70)], turret=(-.07, -.35, .34, 1.33, 1.75, 1.84), pitch=.087),
    'T38': dict(w=.90, yt=1.04, tw=.22, wheels=[.93, .33, -.43, -1.0], sprocket=(1.54, .58, .27), idler=(-1.48, .47, .19), rollers=[(.44, .73), (-.48, .70)], turret=(.0, .50, .36, 1.10, 1.51, 1.60), pitch=.087)}


def mg_turret(M, cx, cy, r, z0, z1, z2, gun_z):
    """a little drum with a slanting edge round its roof, one machine gun"""
    t = M.part('turret', (cx, cy, z0), 'hull')
    with t.at((cx, cy, 0)):
        with t.core(): t.lathe([(r, z0), (r, z1), (r * .73, z2), (0, z2)], 18)
        t.lathe([(r + .03, z0 - .005), (r + .03, z0 + .025), (r, z0 + .025)], 18, caps=False)
        with t.core(2), t.of(rivet=.07): t.box(r * .66, r + .05, -r * .72, r * .72, z0 + .05, z1 - .03)
        for s in (1, -1):
            with t.frame((0, s * r, gun_z + .03), (1, 0, 0), (0, s, 0)):
                t.disc(.035, .03, 6); t.box(-.12, -.05, -.015, .015, 0, .015, False)
        with t.at((0, 0, z2)):
            o = [(x, y) for x, y in circle(r * .66, 14) if x < .02]; opening(t, o); lid(t, o, -.01, 105, .018)
            for y in (-.12, .12): t.hinge(0, y, .09, .014, 90)
            t.handle(.12, 0, rz=90)
    g = M.part('gun', (cx + r + .02, cy + .05, gun_z), 'turret')
    with g.at((cx + r + .02, cy + .05, gun_z)):
        with g.at((0, 0, 0), ry=90): g.disc(.10, .045, 12); g.dome(.07, .05, 10, 2, .04)
        with g.at((.08, 0, 0)): mg(g, .34, .012, .022)
        g.far_tube((.05, 0, 0), (.40, 0, 0), .025, .02)
    M.place('muzzle', (cx + r + .44, cy + .05, gun_z), 'gun'); M.place('muzzle_mg', (cx + r + .44, cy + .05, gun_z), 'gun'); M.place('hatch_commander', (cx - .10, cy, z2), 'turret')


def hull37(m, w):
    side = [(-1.18, .32), (1.12, .32), (1.76, .92), (1.80, .99), (.50, 1.06), (-1.86, 1.06), (-1.46, .62)]
    with m.core(): m.shell(side, w, {2: 0, 5: .09, 1: .10})
    with m.core(), m.of(rivet=.09): m.hexa([(.58, -.775, 1.02), (.58, .775, 1.02), (-1.86, .775, 1.05), (-1.86, -.775, 1.05)], [(.48, -.76, 1.30), (.48, .76, 1.30), (-.55, .76, 1.30), (-.55, -.76, 1.30)], False, False)
    with m.core(), m.of(rivet=.10):
        m.quad((-.55, -.76, 1.30), (.48, -.76, 1.30), (.48, .76, 1.30), (-.55, .76, 1.30))
    m.mark('body')
    for q in (1, -1):                                                 # the cork floats over the tracks
        a, b = sorted((q * .785, q * 1.0))
        with m.core(): m.hexa([(1.84, a, .92), (1.84, b, .92), (-1.72, b, .92), (-1.72, a, .92)], [(1.87, a, 1.0), (1.87, b, 1.0), (-1.84, b, 1.125), (-1.84, a, 1.125)])
        for x in (1.31, .30, -.78, -1.58): m.rivets((x, q * 1.0, .93), (x, q * 1.0, 1.0 + (1.87 - x) * .034), (0, q, 0), .04, .04)
    with m.frame((.535, 0, 1.03), (0, 1, 0), (1, 0, .36)):            # front of the box: a long flap in the middle, a slit for the driver; y runs up
        with m.at((-.18, .16, 0)): m.prism_flat(rounded([(-.23, -.10), (.23, -.10), (.23, .10), (-.23, .10)], .09, 2), .03)
        m.box(.33, .55, .11, .19, 0, .025, False, .008)
        with m.of('dark'), m.drawn(): m.box(.38, .50, .145, .16, .025, .029)
    with m.at((.0, .44, 1.30)):                                       # the driver's hatch
        with m.core(2): m.prism_flat(rounded([(-.42, -.32), (.58, -.32), (.58, .32), (-.42, .32)], .26, 3), .055, .08)
        with m.at((0, 0, .055)):
            m.hinge(-.05, .16, .10, .015); m.hinge(-.05, -.16, .10, .015); m.handle(-.32, 0, .1)
    with m.at((-.68, 0, 1.285)), m.core(2): m.prism_flat(rounded([(-.10, -.70), (.12, -.70), (.12, .70), (-.10, .70)], .10, 3), .10, .10)
    with m.frame((-1.0, 0, 1.232), (-1.31, 0, -.25), (-.25, 0, 1.31)):  # engine cover; x to the rear
        with m.core(2): m.box(.05, .66, -.49, .49, -.01, .075, False, .02)
        with m.of(rivet=.07): m.panel(.0, .72, -.53, .53, .012)
        with m.at((0, 0, .075)): m.grille(.32, .62, -.40, .40, 7, 0, .015)
        with m.at((.18, 0, .075)): m.disc(.07, .03, 8)
        with m.at((.18, .62, 0)): m.disc(.08, .05, 10); m.disc(.05, .08, 8)
    with m.at((-.94, 0, 1.33)), m.of('rust'): m.lathe([(.045, -.62), (.075, -.58), (.075, .22), (.045, .26)], 9, 'y')
    pipe(m, [(-.94, .24, 1.33), (-.94, .42, 1.33), (-1.02, .60, 1.32)], .03, 6)
    m.mark('deck')
    headlamp(m, .52, .86, 1.17, .055, (.48, .86, 1.05)); headlamp(m, .52, -.86, 1.17, .055, (.48, -.86, 1.05))
    with m.at((0, .90, 1.075), ry=2): m.shovel(.85, 0, .95); m.crowbar(-.35, .03, 1.1)
    with m.at((0, -.90, 1.10), ry=2): box(m, -.75, -.25, -.09, .09, .10, 2); tarp(m, .60, 0, .8, .06)
    rope(m, [(1.55, .10, 1.015), (1.2, .45, 1.03), (.75, .30, 1.055), (.95, -.1, 1.04), (1.45, -.05, 1.02)], .012, mat='canvas')
    for y in (.4, -.4): shackle(m, y, .86, 1.74)


def hull38(m, w):
    side = [(-1.15, .30), (1.35, .30), (1.74, .55), (1.80, .92), (.50, .985), (-1.56, .98), (-1.50, .60)]
    with m.core(): m.shell(side, w, {2: .10, 5: .09, 1: .10})
    with m.core(), m.of(rivet=.09): m.hexa([(.55, -.895, .97), (.55, .895, .97), (-1.54, .895, .97), (-1.54, -.895, .97)], [(.50, -.89, 1.115), (.50, .89, 1.115), (-.60, .89, 1.115), (-.60, -.89, 1.115)], False, False)
    with m.core(), m.of(rivet=.10): m.quad((-.60, -.89, 1.115), (.50, -.89, 1.115), (.50, .89, 1.115), (-.60, .89, 1.115))
    m.mark('body')
    for q in (1, -1):
        a, b = sorted((q * .905, q * 1.165))
        with m.core(): m.box(-1.72, 1.88, a, b, .905, .935)
    with m.core(2):                                                   # the driver's box, right
        with m.of(rivet=.09): m.hexa([(.47, -.905, .98), (.47, -.15, .98), (-.24, -.15, .98), (-.24, -.905, .98)], [(.42, -.90, 1.195), (.42, -.16, 1.195), (-.24, -.16, 1.195), (-.24, -.90, 1.195)], False)
    with m.frame((.445, -.53, 1.08), (0, 1, 0), (1, 0, .23)):
        m.box(-.24, .24, -.06, .08, 0, .03, False, .01)
        with m.of('dark'), m.drawn(): m.box(-.10, .10, .0, .018, .03, .034)
    with m.at((-.02, -.53, 1.195)): m.panel(-.20, .36, -.33, .33, .015); m.handle(.2, .2); m.hinge(-.21, .2, .1, .014, 90); m.hinge(-.21, -.2, .1, .014, 90)
    with m.at((-.42, -.60, 1.115)): m.panel(-.16, .15, -.22, .20, .03, .02)
    with m.at((-.40, -.08, 1.115)): m.panel(-.16, .14, -.24, .24, .012)
    with m.frame((-.62, 0, 1.11), (-.94, 0, -.135), (-.135, 0, .94)):  # x to the rear, y to the right
        with m.core(2): m.box(.14, .86, .14, .90, -.01, .125, False, .02)
        with m.at((0, 0, .125)): m.grille(.44, .76, .20, .85, 7, 0, .015)
        with m.at((.26, .55, .125)): m.disc(.06, .02, 8)
        with m.at((.45, -.68, 0)): m.disc(.10, .035, 12); m.disc(.055, .05, 8)
        with m.at((.0, -.17, .08)), m.of('rust'): m.lathe([(.05, .20), (.075, .23), (.075, .76), (.045, .80)], 9, 'x')
    pipe(m, [(-1.38, .17, 1.08), (-1.55, .14, 1.06), (-1.63, .12, 1.03)], .03, 6)
    m.mark('deck')
    for y in (.68, -.68):
        with m.at((1.28, y, .945), ry=3): 
            with m.of(rivet=.07): m.panel(-.22, .24, -.17, .17, .012)
    headlamp(m, 1.52, .90, 1.05, .055, (1.48, .90, .93)); headlamp(m, 1.52, -.90, 1.05, .055, (1.48, -.90, .93))
    with m.at((.62, -.14, .975)): m.lathe([(.075, 0), (.075, .12), (.06, .14), (0, .14)], 9)
    with m.at((0, -1.035, .937)): m.shovel(1.2, 0, 1.05); box(m, -.75, -.30, -.10, .10, .09, 2)
    with m.at((0, 1.035, .937)): m.crowbar(-.75, 0, .95); m.axe(1.1, 0, .7); tarp(m, .25, 0, .8, .06)
    rope(m, [(1.55, .10, .95), (1.2, .45, .955), (.75, .30, .975), (.95, -.1, .965), (1.45, -.05, .95)], .012, mat='canvas')
    for y in (.4, -.4): shackle(m, y, .74, 1.78)


def make(kind='T37'):
    kind = 'T38' if kind in ('T38',) else 'T37'; s = SPEC[kind]; w = s['w']
    M = Model(kind, mats.common({'paint': paint(mud_top=.55)}))
    m = M.part('hull'); (hull37 if kind == 'T37' else hull38)(m, w)
    # the screw and the rudder
    xs = -1.72 if kind == 'T37' else -1.66
    with m.fine():
        with m.at((xs + .08, 0, .60)): m.cyl(.03, -.14, .04, 6, 'x')
        m.poly([(xs - .06, .006, .42), (xs - .30, .006, .50), (xs - .32, .006, .80), (xs - .06, .006, .84)]); m.poly([(xs - .06, -.006, .42), (xs - .30, -.006, .50), (xs - .32, -.006, .80), (xs - .06, -.006, .84)][::-1])
        m.tube([(xs + .25, -.35, .36), (xs + .12, -.1, .40), (xs + .12, .1, .40), (xs + .25, .35, .36)], .018, 4)
    p = M.part('screw', (xs + .02, 0, .60), 'hull')
    with p.at((xs + .02, 0, .60)), p.of('steel'):
        for i in range(3):
            with p.at((0, 0, 0), rx=120 * i): p.poly([(-.02, -.02, .02), (.02, .06, .10), (.02, .04, .17), (-.01, -.03, .18), (-.03, -.06, .10)]); p.poly([(-.02, -.02, .02), (.02, .06, .10), (.02, .04, .17), (-.01, -.03, .18), (-.03, -.06, .10)][::-1])
    with m.both():
        W = s['wheels']
        for a, b in ((W[0], W[1]), (W[2], W[3])):
            for x, k in ((a, 1), (b, -1)): m.prism([(x - .05, .22), (x + .05, .22), (x - .12 * k + .05, .53), (x - .12 * k - .05, .53)], w + .19, w + .225, (False, True))
            c = (a + b) / 2; m.prism([(c - .06, .24), (c + .06, .24), (c + .05, .56), (c - .05, .56)], w, w + .20, (False, True))
            with m.of('steel'), m.at((0, w + .16, .52)): m.lathe([(.035, b + .13), (.045, b + .16), (.045, a - .16), (.035, a - .13)], 6, 'x')
        for x, z in s['rollers']:
            with m.at((x, 0, z)): m.cyl(.03, w - .01, w + .06, 6, 'y')
    m.mark('gear')
    sx, sz, sr = s['sprocket']; ix, iz, ir = s['idler']
    path = belt([(ix, iz, ir)] + [(x, z, .072) for x, z in s['rollers'][::-1]] + [(sx, sz, sr)] + [(x, .225, .185) for x in s['wheels']])
    tracks(M, path, s['yt'], s['tw'], s['pitch'], thick=.028, horn=.05)
    def road(m):
        with m.of('rubber'): m.lathe([(.18, -.05), (.185, -.03), (.185, .03), (.18, .05), (.15, .05)], 12, 'y', caps=False)
        m.lathe([(.15, .045), (.13, .01), (.055, .015), (.045, .06), (0, .06)], 12, 'y', caps=False); holes(m, .095, .028, 6, .016)
    wheels(M, road, [(i + 1, x, .225) for i, x in enumerate(s['wheels'])], s['yt'])
    wheels(M, lambda m: road_wheel(m, .07, .12, .015, dish=.01, hub=.4, hub_out=.02, n=8), [(5, *s['rollers'][0]), (6, *s['rollers'][1])], s['yt'])
    wheels(M, lambda m: (idler_or_sprocket(m, sr, .14, .05, .07, .03, 6, 14, tooth=14, tooth_out=.035, plate=True), holes(m, sr * .62, .042, 6, .072)), [(7, sx, sz)], s['yt'])
    wheels(M, lambda m: idler_or_sprocket(m, ir, .14, .035, .05, .03, 6, 12, spoke=(.05, .04)), [(8, ix, iz)], s['yt'])
    cx, cy, r, z0, z1, z2 = s['turret']; mg_turret(M, cx, cy, r, z0, z1, z2, 1.55 if kind == 'T37' else 1.33)
    M.place('exhaust', (-1.02, .6, 1.32) if kind == 'T37' else (-1.63, .12, 1.03), turn=math.pi); M.place('hitch', (-1.75, 0, .9), turn=math.pi); M.place('smoke', (-1.3, 0, 1.25))
    return M


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 3.8)
