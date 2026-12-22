"""Longer pieces of work of crews, a ditch in the way, and standing about without a rifle. Loaded after work.py."""
import math
import numpy as np
from kit import V, unit, smooth, TAU
from skel import *
from moves import MOVES, Move, N, S, K, move, plant, stand, kneeling, chest_point, about, marching, arms, add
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
def _(t):                                       # a hand on the hip, the other hangs; looks down and up again
    p = free(stand(0.45))
    k = float(smooth(0.3, 0.42, t) * smooth(0.8, 0.68, t))
    p.head = V(14 * S(t), 4 + 16 * k, 3)
    p.hand = [(V(0.03, 0.205, 1.02), V(0.5, -0.75, -0.4), V(-0.6, -0.2, 0.8)), (V(0.02 + 0.01 * S(2 * t), -0.265, 0.85), None, V(1, -0.1, 0))]
    p.elbow = [V(-0.4, 1, 0.2), V(-0.9, -0.4, -0.4)]
    p.open = [0.4, 0.5]
    return p


@move('StandEasy', 9.0)
def _(t):                                       # arms crossed on the breast
    p = free(stand(-0.3 + 0.1 * S(t)))
    p.head = V(-18 * S(t), 3 + 2 * S(3 * t), 0)
    c, r = chest_point(p, V(0.165, -0.095, 1.235))
    d, _ = chest_point(p, V(0.195, 0.075, 1.265))
    p.hand = [(c, r @ V(0.05, -0.98, 0.10), r @ V(0.1, 0.2, 1)), (d, r @ V(0.05, 0.98, 0.10), r @ V(0.1, -0.2, 1))]
    p.elbow = [V(-0.1, 0.9, -1), V(-0.1, -0.9, -1)]
    p.open = [0.2, 0.2]
    return p


@move('StandSling', 9.0)
def _(t):                                       # the left forearm in its sling (*Wounded.1), the right hand supports it or hangs
    p = free(stand(0.3))
    p.head = V(10 * S(t), 14 + 3 * S(2 * t), 0)
    k = float(smooth(0.25, 0.40, t) * smooth(0.85, 0.70, t))
    c, r = chest_point(p, V(0.225, -0.015, 1.165))
    p.hand[0] = (c, r @ V(0.25, -0.95, 0.12), r @ V(0.1, 0.1, 1))
    lo, up = V(0.02, -0.265, 0.85), c + r @ V(0.02, 0.10, -0.075)
    p.hand[1] = (lo * (1 - k) + up * k + V(0.10, -0.04, 0) * 4 * k * (1 - k), unit(V(0.2, 0.9, 0.1) * k + V(0, 0, -1) * (1 - k)), unit(V(1, -0.1, 0.0)))
    p.elbow = [V(-0.4, 0.8, -1), V(-0.6, -0.8, -0.6)]
    p.open = [0.35, 0.4]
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


# ---- Down on a knee with empty hands ----  crews and orderlies who wait: Kneel is the rifleman's and leaves their hands in the air
def one_knee(lean=6, low=0.0):
    p = free(kneeling(lean, low))
    p.head = V(0, 0, 0)
    return p


@move('KneelEasy', 7.0)
def _(t):                                       # the left forearm on the raised knee, the right hand on the thigh
    p = one_knee(8)
    r, at = solve(p)
    knee = at[SHIN]
    p.hand = [(knee + V(0.02, -0.06, 0.055), V(0.55, -0.8, -0.1), V(0.2, 0.2, 0.9)), (at[SHIN + 3] + V(-0.08, 0.0, 0.10), V(0.85, 0.2, -0.35), V(0.2, 0.9, 0.2))]
    p.elbow = [V(-0.4, 0.9, -0.2), V(-0.7, -0.8, 0.1)]
    p.head = V(24 * S(t), 4 + 4 * S(2 * t), 0)
    p.open = [0.4, 0.4]
    return p


@move('KneelEasy', 8.0)
def _(t):                                       # leaning ahead on both forearms, looks to the front, then to his neighbour
    p = one_knee(20)
    k = float(smooth(0.45, 0.52, t) * smooth(0.85, 0.76, t))
    r, at = solve(p)
    knee = at[SHIN]
    p.hand = [(knee + V(0.10, -0.05, 0.06), V(0.6, -0.7, -0.3), V(0.3, 0.3, 0.9)), (knee + V(0.05, -0.09, 0.075), V(0.6, 0.65, -0.3), V(0.3, -0.3, 0.9))]
    p.elbow = [V(-0.3, 1, -0.4), V(-0.4, -1, -0.4)]
    p.head = V(-52 * k, 8 - 6 * k + 2 * S(3 * t), 0)
    p.open = [0.3, 0.3]
    return p


# ---- Wounded who walk ----
a = marching(lean=6, crouch=0.02, duty=0.66, ahead=0.28, metres=1.05, sway=0.022, chest=3)
for i, p in enumerate(a):                       # the left forearm in a sling (the variants *Wounded.1 have it)
    t = i / N
    free(p)
    p.head = V(6, 14 + 3 * S(2 * t), 0)
    c, r = chest_point(p, V(0.225, -0.015, 1.165))
    p.hand[0] = (c, r @ V(0.25, -0.95, 0.12), r @ V(0.1, 0.1, 1))
    p.elbow[0] = V(-0.4, 0.8, -1)
    p.open = [0.35, 0.4]
arms(a, (1,), 12, 4, 20)
add('WalkSling', a, 1.35, 1.05)


# ---- Maps, telephone, wireless ----
@move('MapRead', 9.0)
def _(t):                                       # stands with the map in both hands, looks up at the country and down again; Prop_Map
    p = free(stand(0.25))
    k = float(smooth(0.40, 0.48, t) * smooth(0.75, 0.66, t))
    c, r = chest_point(p, V(0.36, 0.0, 1.17))
    r = r @ rot(0, -32)
    p.prop, p.propr = c, r
    p.hand = [(c + r @ V(-0.06, 0.225, -0.015), r @ unit(V(0.75, -0.45, 0.1)), r @ V(0.2, -0.3, 1)), (c + r @ V(-0.06, -0.225, -0.015), r @ unit(V(0.75, 0.45, 0.1)), r @ V(0.2, 0.3, 1))]
    p.elbow = [V(-0.6, 0.8, -0.8), V(-0.6, -0.8, -0.8)]
    p.head = V(18 * k * S(1.5 * t), 30 * (1 - k) + 2 * k + 2 * S(3 * t) * (1 - k), 0)
    p.open = [0.1, 0.1]
    return p


@move('MapTable', 8.0)
def _(t):                                       # bent over a table 0.45 m ahead and 0.75 m high (a tailboard, a case): one hand carries, the other shows a way on the map
    p = free(stand(0.3))
    plant(p, 0, 0.10, 0.15), plant(p, 1, -0.10, -0.15)
    p.hips, p.hipr, p.spine = V(-0.06, 0, 0.90), rot(-4, 34), V(-6 - 5 * S(t), 28, 0)
    k = 0.5 - 0.5 * K(t)
    p.hand = [(V(0.50, 0.24, 0.80), V(0.75, -0.2, -0.45), V(0.3, -0.9, 0)), (V(0.56 + 0.10 * k, -0.18 + 0.18 * k, 0.80 + 0.015 * S(4 * t)), V(0.8, 0.15, -0.55), V(0.2, 0.8, 0.4))]
    p.elbow = [V(-0.5, 0.9, 0), V(-0.4, -0.9, -0.2)]
    p.head = V(-6 + 10 * k, 30, 0)
    p.prop, p.propr = V(0.66, 0.02, 0.757), np.eye(3)
    p.open = [0.6, 0.15]
    return p


@move('Phone', 8.0)
def _(t):                                       # on a knee beside the telephone, the handset at the left ear, the right hand notes on the thigh; Prop_Phone
    p = one_knee(10)
    p.head = V(-8 + 5 * S(t), 14 + 3 * S(3 * t), -6)
    r, at = solve(p)
    ear = at[HEAD] + r[HEAD] @ (V(0.028, 0.118, 1.615) - JOINT[HEAD])
    x = r[HEAD] @ unit(V(-0.35, 0.05, 1))
    y = unit(np.cross(r[HEAD] @ V(0, 1, 0), x))
    p.prop, p.propr = ear, np.stack([x, y, unit(np.cross(x, y))], 1)       # its cups towards the head
    p.hand[0] = (ear + r[HEAD] @ V(0.0, 0.022, -0.01), r[HEAD] @ unit(V(0.75, 0.0, 0.55)), r[HEAD] @ V(-0.5, 0.1, 0.8))
    knee = at[SHIN]
    p.hand[1] = (knee + V(0.02 + 0.03 * S(5 * t), -0.12, 0.075), V(0.75, 0.5, -0.3), V(0.1, 0.4, 0.9))
    p.elbow = [V(0.2, 1, -0.5), V(-0.5, -0.9, -0.3)]
    p.open = [0.0, 0.0]
    return p


@move('Wireless', 7.0)
def _(t):                                       # sits on a case 0.38 m high before the set, 0.45 m ahead at 0.60 m: one hand on its knob, the other on the key or a pad
    p = free(Pose())
    p.hips, p.hipr, p.spine = V(-0.08, 0, 0.47), rot(0, 8), V(2, 24 + S(t), 0)
    plant(p, 0, 0.30, 0.18, yaw=12), plant(p, 1, 0.26, -0.18, yaw=-12)
    p.knee = [V(0.7, 0.4, 0.7), V(0.7, -0.4, 0.7)]
    p.head = V(8 * S(t), 16, 4)
    p.hand = [(V(0.42, 0.13 + 0.01 * S(2 * t), 0.70), V(0.9, -0.1, 0.2), V(0.1, -0.3 + 0.4 * S(2 * t), 0.9)), (V(0.38, -0.12, 0.60 + 0.006 * (int(t * 24) % 3 == 0)), V(0.85, 0.15, -0.4), V(0.2, 0.7, 0.5))]
    p.elbow = [V(-0.3, 0.9, -0.6), V(-0.3, -0.9, -0.5)]
    p.open = [0.3, 0.2]
    return p


a = marching(lean=16, crouch=0.04, duty=0.65, ahead=0.30, metres=1.15, sway=0.02, chest=4)
for i, p in enumerate(a):                       # lays cable: the drum on his back, the right hand lets the wire run behind him
    t = i / N
    free(p)
    p.head = V(-10 + 8 * S(t), 12, 0)
    p.hand[1] = (V(-0.24, -0.30, 0.86 + 0.01 * S(2 * t)), V(-0.35, 0.1, -0.9), V(0.8, 0.5, 0))
    p.elbow[1] = V(-1, -0.5, 0.2)
    p.open = [0.4, 0.1]
arms(a, (0,), 16, 6, 24)
add('LayCable', a, 1.15, 1.15)


# ---- Engineers ----
@move('LayMine', 7.0, loop=False)
def _(t):                                       # on a knee: sets the mine from the right into its hole 0.42 m ahead, then draws earth over it; Prop_Mine
    p = one_knee(44)
    p.hips, p.hipr, p.spine = V(-0.12, 0, 0.40), rot(-6, 52), V(0, 44, 0)
    a, b = float(smooth(0.02, 0.35, t)), float(smooth(0.42, 0.50, t))
    c = V(0.32 + 0.12 * a, -0.30 * (1 - a), 0.40 - 0.38 * float(smooth(0.18, 0.36, t)) + 0.10 * math.sin(math.pi * a))
    c[2] = max(c[2], 0.02)
    p.prop, p.propr = c, rot(0, 6 * (1 - a))
    f = b * (0.5 - 0.5 * K(3 * (t - 0.5)))
    p.hand = [(c + V(-0.02 + 0.16 * f, 0.15 + 0.10 * f, 0.045), V(0.7, -0.45, -0.5), V(0.3, -0.3, 0.9)), (c + V(-0.02 + 0.16 * f, -0.15 - 0.10 * f, 0.045), V(0.7, 0.45, -0.5), V(0.3, 0.3, 0.9))]
    p.elbow = [V(-0.3, 1, 0), V(-0.3, -1, 0)]
    p.head = V(-24 * (1 - a), 34, 0)
    p.open = [0.25 + 0.4 * b, 0.25 + 0.4 * b]
    return p


@move('CutWire', 2.6)
def _(t):                                       # on both knees low before the wire, 0.55 m ahead at 0.45 m: closes the cutters, opens them, reaches on; Prop_Cutter
    p = one_knee(24)
    p.hips = V(-0.06, 0, 0.44)
    k = max(0.0, S(t))
    c = V(0.50, -0.02 + 0.04 * S(t), 0.50)
    p.prop, p.propr = c, rot(4 * S(t), -4)
    p.hand = [(c + V(-0.25, 0.095 - 0.045 * k, 0), V(0.9, -0.1, 0.0), V(0.1, 0.2, 1)), (c + V(-0.25, -0.095 + 0.045 * k, 0), V(0.9, 0.1, 0.0), V(0.1, -0.2, 1))]
    p.elbow = [V(-0.3, 1, -0.2), V(-0.3, -1, -0.2)]
    p.head = V(0, 16, 0)
    p.open = [0.0, 0.0]
    return p


for end in (0, 1):                              # a beam or plank of 4 m on the right shoulders of two men, 1.45 m before and behind its middle; the second out of step; Prop_Beam with the first
    a = marching(lean=6, crouch=0.02, duty=0.64, ahead=0.33, metres=1.25, chest=2, yaws=4)
    if end:
        a = a[N // 2:] + a[:N // 2]
    for i, p in enumerate(a):
        t = i / N
        free(p)
        z = 1.545 + 0.004 * S(2 * t)
        p.head = V(8, 5, -8)
        p.prop, p.propr = V(-1.45 if end == 0 else 1.45, -0.185, z + 0.02), np.eye(3)
        p.hand[1] = (V(0.24, -0.295, z - 0.02), V(-0.1, 0.35, 0.9), V(-0.9, 0.1, 0.1))
        p.elbow[1] = V(0.3, -0.6, -1)
    arms(a, (0,), 15, 5, 24)
    add('CarryBeam', a, 1.15, 1.25)


for side in (0, 1):                             # paddles in an assault boat or raft: on the side 0.36 m high, one foot inside; variant 0 at the left side, 1 at the right; Prop_Paddle
    g = 1 - 2 * side
    out = []
    for i in range(N):
        t = i / N
        p = free(Pose())
        reach = K(t)                            # 1: ahead, -1: behind
        up = max(0.0, -S(t))                    # out of the water on the way forward
        p.hips, p.hipr, p.spine = V(-0.10, 0, 0.45), rot(8 * g, 6 + 8 * reach), V(-16 * g * reach, 14 + 8 * reach, 6 * g)
        plant(p, 0, 0.26, 0.15, yaw=8), plant(p, 1, 0.22, -0.15, yaw=-8)
        p.knee = [V(0.7, 0.3, 0.7), V(0.7, -0.3, 0.7)]
        d = unit(V(-0.55 * reach, -0.30 * g, 1.0))        # from the blade to the upper end
        c = V(0.34 + 0.17 * reach, 0.36 * g, 0.70 + 0.14 * up)
        p.prop, p.propr = c, np.stack([unit(np.cross(V(0, 1, 0), d)), unit(np.cross(d, np.cross(V(0, 1, 0), d))), d], 1)
        lo, hi = c - d * 0.08, c + d * 0.44
        near, off = side, 1 - side
        p.hand[near] = (lo, V(0.6, 0.55 * g, -0.4), V(0.1, 0, 1))
        p.hand[off] = (hi, V(0.5, 0.5 * g, 0.5), V(-0.3, 0.8 * g, 0.2))
        p.elbow = [V(-0.3, 0.9, -0.3), V(-0.3, -0.9, -0.3)]
        p.head = V(6 * g, 4, 0)
        out.append(p)
    MOVES.setdefault('Paddle', []).append(Move(out, 1.9))


@move('Hammer', 1.9)
def _(t):                                       # drives a stake 0.75 m ahead, its head at 0.70 m, with a sledge hammer; Prop_Hammer
    p = free(Pose())
    u = float(smooth(0.02, 0.52, t) * (1 - smooth(0.60, 0.74, t)))     # 1: over the shoulder
    plant(p, 0, 0.20, 0.20, yaw=8), plant(p, 1, -0.16, -0.18, yaw=-22)
    p.hips, p.hipr, p.spine = V(0.0, 0, 0.88 + 0.04 * u), rot(-8 * u, 18 - 14 * u), V(-14 * u, 26 - 24 * u, 0)
    p.head = V(6 * u, 16 + 4 * u, 0)
    a = math.radians(82 - 190 * u)              # the shaft's lean ahead of upright
    d = unit(V(math.sin(a), -0.12 * u, math.cos(a)))
    c = V(0.24 - 0.10 * u, -0.04 - 0.05 * u, 0.80 + 0.62 * u)
    p.prop, p.propr = c, np.stack([unit(np.cross(V(0, 1, 0), d)), unit(np.cross(d, np.cross(V(0, 1, 0), d))), d], 1)
    p.hand = [(c - d * 0.22, V(0.6, -0.7, 0.1), V(0.2, 0.1, 1)), (c + d * (0.20 * u), V(0.6, 0.7, 0.1), V(0.2, -0.1, 1))]
    p.elbow = [V(-0.3, 1, -0.4), V(-0.3, -1, -0.2)]
    p.open = [0.0, 0.0]
    return p


@move('FixEngine', 6.0)
def _(t):                                       # bent under a bonnet, its edge 0.35 m ahead at 0.95 m, both hands at work inside
    p = free(stand(0.2))
    plant(p, 0, 0.04, 0.15), plant(p, 1, -0.18, -0.15)
    p.hips, p.hipr, p.spine = V(-0.16, 0, 0.92), rot(3 * S(t), 34), V(4 * S(t), 24, 0)
    p.head = V(10 * S(t), 16, 0)
    p.hand = [(V(0.52, 0.16, 0.99), V(0.85, -0.3, -0.3), V(0.2, 0.3, 0.9)), (V(0.55 + 0.03 * S(4 * t), -0.10 + 0.03 * K(4 * t), 0.95), V(0.85, 0.25, -0.4), V(0.3 * S(4 * t), 0.6, 0.7))]
    p.elbow = [V(-0.4, 1, 0.2), V(-0.4, -1, 0.2)]
    p.open = [0.3, 0.1]
    return p


def saluting():
    a = free(stand(0))
    b = a.copy()
    for p in (a, b):
        p.hips, p.hipr, p.spine, p.head = V(0, 0, 0.955), rot(), V(0, -2, 0), V(0, 0, 0)
        plant(p, 0, 0, 0.07, yaw=14), plant(p, 1, 0, -0.07, yaw=-14)
        for s in (0, 1):
            g = 1 - 2 * s
            p.hand[s] = (V(0.01, 0.235 * g, 0.86), None, V(1, 0, 0))
            p.elbow[s] = V(-0.9, 0.4 * g, 0)
        p.open = [0.5, 0.5]
    b.hand[1] = (V(0.105, -0.135, 1.665), unit(V(0.05, 0.75, 0.55)), V(0.4, 0, 0.6))
    b.elbow[1] = V(0.2, -1, -0.15)
    b.open = [0.5, 0.0]
    return a, b


a, b = saluting()
between('Salute', 2.6, [(0, a), (0.20, b), (0.66, b), (0.86, a), (1, a)], 'StandEasy', 'StandEasy')
