"""Longer pieces of work of crews, a ditch in the way, and standing about without a rifle. Loaded after work.py."""
import math
import numpy as np
from kit import V, unit, smooth, TAU
from skel import *
from moves import MOVES, Move, N, S, K, move, plant, stand, kneeling, chest_point, about
from fight import between, pose, shift, turned
from work import free


# ---- Standing without a weapon ----  policemen, railwaymen, sailors, townspeople
@move('StandEasy', 9.0)
def _(t):                                       # hands behind the back
    p = free(stand(0.15 * S(t)))
    p.head = V(28 * S(t) * abs(S(t)), 2, 0)
    p.hand = [(V(-0.165, 0.035, 0.96), V(-0.1, -0.85, -0.3), V(-0.2, 0.3, 1)), (V(-0.175, -0.035, 0.99), V(-0.1, 0.85, -0.3), V(-0.2, -0.3, 1))]
    p.elbow = [V(-0.7, 0.9, 0), V(-0.7, -0.9, 0)]
    p.open = [0.3, 0.3]
    return p


@move('StandEasy', 10.0)
def _(t):                                       # the arms hang, the weight goes from one leg to the other
    k = float(smooth(0.1, 0.25, t) * smooth(0.75, 0.6, t))
    p = free(stand(0.5 - 0.8 * k, 4 * S(t)))
    p.head = V(-24 + 40 * k, 2 + 3 * S(2 * t), 0)
    for s in (0, 1):
        g = 1 - 2 * s
        p.hand[s] = (V(0.03 + 0.01 * S(t), 0.255 * g + 0.03 * (0.5 - k), 0.85), None, V(1, 0.1 * g, 0))
        p.elbow[s] = V(-0.9, 0.4 * g, -0.4)
    p.open = [0.55, 0.55]
    return p


@move('StandEasy', 8.0)
def _(t):                                       # a hand on the hip, the other at the chin, thinking or listening
    p = free(stand(0.45))
    p.head = V(12 * S(t), 5 + 2 * S(2 * t), 3)
    c, r = chest_point(p, V(0.135, 0.02, 1.475))
    p.hand = [(V(0.03, 0.205, 1.02), V(0.5, -0.75, -0.4), V(-0.6, -0.2, 0.8)), (c, r @ V(-0.3, 0.45, 0.8), r @ V(-0.4, 0.8, -0.2))]
    p.elbow = [V(-0.4, 1, 0.2), V(0.3, -0.5, -1)]
    p.open = [0.4, 0.05]
    return p


# ---- A ditch ----  out of the run over a ditch of up to 1.8 m, and on
def leaping():
    a, f = pose('Run', 4), pose('Run', 4)
    b = pose('Run', 4)                          # pushes off
    b.hips, b.hipr, b.spine = V(0.06, 0, 0.80), rot(-8, 16), V(4, 10, 0)
    c = pose('Run', 4)                          # over it: one leg far ahead, the other trailing
    c.hips, c.hipr, c.spine = V(0.02, 0, 1.24), rot(-6, 10), V(4, 10, 0)
    c.footm, c.toe = [None, None], [0, 25]
    c.foot, c.footr = [V(0.56, 0.12, 0.52), V(-0.52, -0.13, 0.62)], [V(2, -14, 0), V(-6, 58, 0)]
    c.knee = [V(1, 0.1, 0.4), V(1, -0.2, 0.1)]
    d = pose('Run', 4)                          # comes down on the left foot
    d.hips, d.hipr, d.spine = V(-0.02, 0, 0.72), rot(-8, 26), V(4, 16, 0)
    d.footm, d.toe = [None, None], [0, 30]
    plant(d, 0, 0.22, 0.11, yaw=2)
    d.foot[1], d.footr[1] = V(-0.36, -0.13, 0.30), V(-6, 50, 0)
    d.knee = [V(1, 0.1, 0.4), V(1, -0.2, 0.2)]
    for p in (b, c, d):                         # the rifle goes along with him
        if p.weapon_on < 0:
            p.weapon = p.weapon + (p.hips - a.hips)
    return a, b, c, d, f


a, b, c, d, f = leaping()
between('JumpDitch', 1.15, [(0, a), (0.18, b), (0.46, c), (0.74, d, 'fall'), (1, f)], 'Run', 'Run', metres=3.6, way0=0.0, way1=1.0)


# ---- Into a tank ----  the way back of ClimbOut: begins on the ground 1.92 m to the left, ends waist deep in a hatch 1.7 m up at the origin
def climbing_in():
    side = lambda p: turned(p, -90)
    a = shift(side(free(stand(0))), (0, 1.92, 0))
    b = side(free(stand(0)))                    # the left foot on the track, both hands on the edge of the hull
    b.hips, b.hipr, b.spine, b.head = V(0.0, 1.52, 1.02), rot(-90, 16), V(0, 16, 0), V(-90, -8, 0)
    b.foot, b.footr = [V(0.11, 1.18, 0.62), V(-0.13, 1.62, 0.10)], [V(-90, 0, 0), V(-98, 34, 0)]
    b.knee = [V(0.3, -1, 0.4), V(-0.2, -1, 0)]
    b.hand = [(V(0.26, 1.05, 1.32), V(0, -0.9, 0.1), V(-1, 0, 0.1)), (V(-0.26, 1.05, 1.32), V(0, -0.9, 0.1), V(1, 0, 0.1))]
    c = side(free(stand(0)))                    # up on the hull beside the turret, a hand on the rim of the hatch
    c.hips, c.hipr, c.spine, c.head = V(-0.02, 0.86, 1.76), rot(-88, 24), V(0, 20, 0), V(-90, 14, 0)
    c.foot, c.footr = [V(0.12, 0.66, 1.20), V(-0.14, 0.98, 1.08)], [V(-88, 0, 0), V(-95, 26, 0)]
    c.knee = [V(0.2, -1, 0.3), V(-0.2, -1, 0.2)]
    c.hand = [(V(0.26, 0.38, 1.80), V(0, -0.8, -0.5), V(-1, 0, 0)), (V(-0.26, 0.38, 1.80), V(0, -0.8, -0.5), V(1, 0, 0))]
    d = side(free(stand(0)))                    # sits on the rim, the legs go in
    d.hips, d.hipr, d.spine, d.head = V(-0.20, 0.22, 1.84), rot(-50, 6), V(20, 12, 0), V(-30, 22, 0)
    d.foot, d.footr = [V(0.14, 0.02, 1.36), V(0.02, -0.12, 1.30)], [V(-40, 20, 0), V(-40, 20, 0)]
    d.knee = [V(1, -0.2, 0.7), V(0.8, -0.8, 0.7)]
    d.hand = [(V(-0.02, 0.42, 1.80), V(0.2, 0.4, -0.8), V(0.9, 0.3, 0)), (V(-0.40, -0.10, 1.80), V(-0.3, -0.4, -0.8), V(0.6, -0.8, 0))]
    e = pose('ClimbOut', 0)
    for p in (b, c, d):
        p.open = [0.6, 0.6]
        for s in (0, 1):
            p.elbow[s] = p.hipr @ V(-0.8, 0.6 * (1 - 2 * s), 0.1)
    return a, b, c, d, e


a, b, c, d, e = climbing_in()
between('ClimbIn', 3.4, [(0, a), (0.24, b), (0.32, b), (0.54, c), (0.60, c), (0.78, d), (1, e)], 'Walk', 'Hatch', side=1.92)


# ---- Horses to the pole ----  he stands at the left shoulder of a horse whose origin is his: lifts the breast collar over its neck, then stoops to buckle the girth, then fastens the trace
def harnessing():
    def at(x, y, hands, hips=0.94, bend=6, back=12, look=10, way=-90):
        p = turned(free(stand(0)), way)
        p.foot = [V(x + 0.14, y, 0), V(x - 0.14, y + 0.12, 0)]
        p.footr = [V(way + 8, 0, 0), V(way - 10, 0, 0)]
        p.hips, p.hipr, p.spine, p.head = V(x, y + 0.03, hips), rot(way, bend), V(0, back, 0), V(way, look, 0)
        p.knee = [V(0.3, -1, 0), V(-0.3, -1, 0)]
        p.hand = [(V(*hands[0]), V(0, -0.95, 0.2), V(-0.5, 0, 0.8)), (V(*hands[1]), V(0, -0.95, 0.2), V(0.5, 0, 0.8))]
        p.elbow = [V(0.8, 0.4, -0.7), V(-0.8, 0.4, -0.7)]
        p.open = [0.2, 0.2]
        return p
    lift = at(0.62, 0.72, ((0.80, 0.34, 1.62), (0.46, 0.34, 1.62)), look=-14)
    down = at(0.62, 0.74, ((0.80, 0.36, 1.26), (0.46, 0.36, 1.26)), back=16, look=8)
    girth = at(0.36, 0.80, ((0.46, 0.38, 0.80), (0.30, 0.36, 0.76)), hips=0.72, bend=26, back=26, look=24)
    girth2 = at(0.36, 0.80, ((0.46, 0.40, 0.86), (0.26, 0.42, 0.66)), hips=0.71, bend=26, back=28, look=26)
    trace = at(-0.20, 0.78, ((-0.02, 0.42, 1.02), (-0.30, 0.44, 0.94)), hips=0.88, bend=14, back=22, look=20)
    start = at(0.62, 0.86, ((0.76, 0.62, 1.05), (0.48, 0.62, 1.05)), back=6)
    return start, lift, down, girth, girth2, trace


s0, lift, down, g1, g2, trace = harnessing()
between('Harness', 9.0, [(0, s0), (0.12, lift), (0.18, lift), (0.28, down), (0.42, g1), (0.48, g2), (0.54, g1), (0.60, g2), (0.74, trace), (0.84, trace), (1, s0)], 'Walk', 'Walk', side=0.86)


# ---- A gun behind its limber ----  the origin is the end of the trail (a-guns' place `hitch`); the man of variant 0 stands at its left, the other at its right, both face the way the trail points
def limbering(way):
    """Stoops for the handle, lifts the trail from 0.25 to 0.75 m, steps back with it by 0.5 m and sets it on the hook. way: 1 at the left, -1 at the right."""
    y = 0.42 * way
    near = 1 if way > 0 else 0                  # the hand on the side of the trail
    def at(x, h, z, bend, back):
        p = free(stand(0))
        plant(p, 0, x + 0.12, y + 0.13), plant(p, 1, x - 0.16, y - 0.13)
        p.hips, p.hipr, p.spine, p.head = V(x - 0.02, y, h), rot(-14 * way, bend), V(0, back, 0), V(-20 * way, 16, 0)
        inner, outer = (V(x + 0.20, 0.09 * way, z), V(0.4, -0.7 * way, -0.5), V(0.9, 0.3 * way, 0.2)), (V(x + 0.24, 0.25 * way, z + 0.02), V(0.4, -0.7 * way, -0.5), V(0.9, 0.3 * way, 0.2))
        p.hand[near], p.hand[1 - near] = inner, outer
        for s in (0, 1):
            g = 1 - 2 * s
            p.elbow[s] = V(-0.7, 0.8 * g, 0)
            p.knee[s] = V(1, 0.3 * g, 0)
        p.open = [0.1, 0.1]
        return p
    a = shift(free(stand(0)), (-0.10, y, 0))
    b, c, d, e = at(-0.10, 0.62, 0.25, 40, 34), at(-0.10, 0.86, 0.72, 20, 16), at(0.40, 0.88, 0.78, 18, 14), at(0.40, 0.84, 0.72, 22, 20)
    f = shift(free(stand(0)), (0.30, y, 0))
    return [(0, a), (0.20, b), (0.28, b), (0.46, c), (0.72, d), (0.84, e), (1, f)]


for way in (1, -1):
    between('LimberUp', 4.2, limbering(way), 'Walk', 'Walk', side=0.42 * way, ahead=0.40)


# ---- The heavy machine gun is set up ----  three men, each at the place where he then serves: HmgFire, HmgFeed, Kneel. The mount and the gun are Prop_Tripod and Prop_Gun; once the round is over the gun's own model stands there
def setting():
    down = kneeling(24)
    free(down)
    def work(x, z, wide=0.20, lean=26, low=0.42, look=20, y=0.0):
        p = free(kneeling(lean))
        p.hips = V(-0.08, 0, low)
        p.head = V(0, look, 0)
        p.hand = [(V(x, y + wide, z), V(0.8, -0.2, -0.4), V(0.3, -0.8, 0.5)), (V(x, y - wide, z), V(0.8, 0.2, -0.4), V(0.3, 0.8, 0.5))]
        p.elbow = [V(-0.3, 1, -0.3), V(-0.3, -1, -0.3)]
        p.open = [0.25, 0.25]
        return p
    # the mount: comes down with it, spreads the legs, presses them into the ground, goes back to the seat
    m0 = free(stand(0))
    m0.hand = [(V(0.26, 0.17, 1.12), V(0.6, -0.5, 0.4), V(0, -0.2, 1)), (V(0.26, -0.17, 1.12), V(0.6, 0.5, 0.4), V(0, 0.2, 1))]
    m0.elbow = [V(-0.5, 0.8, -0.8), V(-0.5, -0.8, -0.8)]
    m1, m2, m3 = work(0.42, 0.34, 0.16, 30), work(0.36, 0.20, 0.24, 46, 0.34, 26), work(0.42, 0.42, 0.14)
    # the props hang between the hands
    for p, c, tip in ((m0, V(0.27, 0, 1.10), 80), (m1, V(0.52, 0, 0.30), 40), (m2, V(0.52, 0, 0.10), 6), (m3, V(0.52, 0, 0.10), 6)):
        p.prop, p.propr = c, about(0, tip)
    g = [work(0.40, 0.70, 0.10, 18, 0.46, 10), work(0.44, 0.50, 0.08, 24, 0.42, 16), work(0.40, 0.48, 0.06, 26, 0.42, 18)]
    g0 = free(stand(0))
    g0.hand = [(V(0.36, 0.12, 1.10), V(0.8, -0.4, 0.2), V(0, 0.1, 1)), (V(0.10, -0.24, 1.06), V(0.8, 0.4, 0.2), V(0, -0.1, 1))]
    g0.elbow = m0.elbow
    for p, c, tip in ((g0, V(0.22, -0.06, 1.10), 24), (g[0], V(0.42, 0, 0.72), 6), (g[1], V(0.46, 0, 0.50), 0), (g[2], V(0.46, 0, 0.50), 0)):
        p.prop, p.propr = c, about(0, -tip)
    feed = [free(stand(0)), work(0.32, 0.30, 0.10, 42, 0.36, 26), work(0.44, 0.44, 0.10, 26, 0.42, 14, 0.04)]
    return (m0, m1, m2, m3), (g0, *g), feed


mount, gun, feed = setting()
last, laid = pose('HmgFire'), pose('HmgFeed')
last.prop, last.propr, laid.prop, laid.propr = mount[3].prop, mount[3].propr, gun[3].prop, gun[3].propr
between('HmgSetMount', 5.0, [(0, mount[0]), (0.22, mount[1], 'fall'), (0.30, mount[1]), (0.50, mount[2]), (0.62, mount[2]), (0.76, mount[3]), (1, last)], 'CarryHeavy', 'HmgFire')
between('HmgSetGun', 5.0, [(0, gun[0]), (0.45, gun[0]), (0.60, gun[1]), (0.74, gun[2]), (0.84, gun[3]), (1, laid)], 'CarryHeavy', 'HmgFeed')
between('HmgSetBelt', 5.0, [(0, feed[0]), (0.30, feed[0]), (0.46, feed[1]), (0.66, feed[1]), (0.80, feed[2]), (0.90, feed[2]), (1, pose('HmgFeed'))], 'Walk', 'HmgFeed')
