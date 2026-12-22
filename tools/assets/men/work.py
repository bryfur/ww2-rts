"""What civilians do: work in field, yard and market, and the roads of September 1939. Loaded after life.py. No one carries a weapon."""
import math
import numpy as np
from kit import V, unit, smooth, TAU
from skel import *
from moves import MOVES, Move, N, S, K, move, plant, stand, kneeling, lay_leg, lying, chest_point, swing, arms, add, marching, running, about
from fight import between, pose

GONE = V(0, 0, -3)


def free(p):
    p.weapon = GONE
    return p


def walking(metres=1.45, **more):
    a = marching(metres=metres, **more)
    for p in a:
        free(p)
    return a


# ---- On foot ----
a = walking(lean=3)
arms(a, (0, 1), 18, 3, 20)
add('Walk', a, 1.10, 1.45)
a = walking(1.30, lean=3, sway=0.024, tip=4.0, yaws=8, ahead=0.34, apart=0.065)
arms(a, (0, 1), 13, 3, 26)
add('Walk', a, 1.05, 1.30)
a = walking(1.05, lean=12, crouch=0.045, duty=0.66, ahead=0.29, push=36, lift=0.022, sway=0.020)
for i, p in enumerate(a):                       # old, with a stick in the right hand, which goes with the left foot
    t = i / N
    p.head = V(4 * S(t), 10, 0)
    u = (t + 0.02) % 1
    x = 0.33 - 1.05 * u if u < 0.55 else -0.2475 + 0.5775 * (u - 0.55) / 0.45
    z = 0.0 if u < 0.55 else 0.06 * math.sin(math.pi * (u - 0.55) / 0.45)
    top = V(0.13 + 0.45 * x, -0.27, 0.84 + 0.4 * z)
    foot = V(x + 0.03, -0.29, z)
    p.prop, p.propr = top, frame(unit(foot - top), V(0, 1, 0))
    p.hand[1] = (top + V(-0.03, -0.01, 0.09), V(0.35, 0.1, -0.95), V(0.9, 0.3, 0.2))
    p.elbow[1] = V(-0.8, -0.6, -0.4)
    p.open = [0.35, 0.0]
arms(a, (0,), 12, 4, 24)
add('OldWalk', a, 1.30, 1.05)


@move('OldStand', 8.0)
def _(t):                                       # both hands on the stick
    p = free(stand(0.2 * S(t)))
    p.hips, p.hipr, p.spine = V(-0.05, 0, 0.93), rot(0, 8), V(2 * S(t), 14 + S(2 * t), 0)
    p.head = V(16 * S(t), 2, 0)
    top = V(0.26, -0.02, 0.86)
    p.prop, p.propr = top, frame(unit(V(0.33, -0.03, 0) - top), V(0, 1, 0))
    p.hand = [(top + V(-0.075, 0.03, 0.045), V(0.7, -0.45, -0.5), V(0.4, 0.6, 0.7)), (top + V(-0.075, -0.03, 0.065), V(0.7, 0.45, -0.5), V(0.4, -0.6, 0.7))]
    p.elbow = [V(-0.6, 0.8, -0.5), V(-0.6, -0.8, -0.5)]
    p.open = [0.1, 0.1]
    return p


# ---- Work ----
@move('Scythe', 2.6)
def _(t):                                       # a wide even cut from the right to the left, then back
    p = free(Pose())
    y = 42 * K(t)
    plant(p, 0, 0.10, 0.22, yaw=16), plant(p, 1, -0.06, -0.22, yaw=-16)
    p.knee = [V(1, 0.35, 0), V(1, -0.35, 0)]
    p.hips, p.hipr, p.spine = V(0, -0.03 * K(t), 0.90), rot(-0.35 * y, 12), V(-0.75 * y, 20, 0)
    p.head = V(-0.5 * y, 18, 0)
    c, r = chest_point(p, V(0.33, 0.0, 0.93))
    d = rot(-y - 28)
    p.prop, p.propr = c, d @ rot(0, 30)
    p.onprop = [True, True]
    p.hold = [(V(-0.24, 0, 0.02), V(-0.2, 0, 1), V(0, -1, 0)), (V(0.10, -0.02, 0.02), V(-0.2, 0, 1), V(0, 1, 0))]
    p.elbow = [V(-0.6, 0.9, -0.3), V(-0.7, -0.8, -0.2)]
    return p


@move('Hoe', 3.0)
def _(t):                                       # hacks with a hoe
    p = free(Pose())
    u = float(smooth(0.05, 0.42, t) * smooth(0.62, 0.52, t))       # 1: lifted
    plant(p, 0, 0.22, 0.16, yaw=10), plant(p, 1, -0.14, -0.16, yaw=-20)
    p.hips, p.hipr, p.spine = V(-0.04, 0, 0.88 + 0.03 * u), rot(-6, 24 - 14 * u), V(-4, 30 - 20 * u, 0)
    p.head = V(0, 28 - 10 * u, 0)
    p.prop, p.propr = V(0.24 - 0.02 * u, -0.10, 0.80 + 0.34 * u), about(4, -42 + 66 * u)
    p.onprop = [True, True]
    p.hold = [(V(0.25, 0, 0), V(1, 0, 0), unit(V(0, -0.6, 0.8))), (V(0, 0, 0), V(1, 0, 0), unit(V(0, 0.6, -0.8)))]
    p.elbow = [V(-0.4, 1, -0.6), V(-0.5, -1, -0.2)]
    return p


@move('Gather', 5.0)
def _(t):                                       # bent to the ground, both hands pick (potatoes, ears, beets), now and then into the basket at the left
    p = free(Pose())
    k = float(smooth(0.62, 0.72, t) * smooth(0.95, 0.85, t))
    plant(p, 0, 0.14, 0.20, yaw=12), plant(p, 1, -0.02, -0.18, yaw=-14)
    p.knee = [V(1, 0.3, 0), V(1, -0.3, 0)]
    p.hips, p.hipr, p.spine = V(-0.20, 0.02 * k, 0.66), rot(10 * k, 62), V(24 * k, 50, 0)
    p.head = V(30 * k, 74 - 10 * k, 0)
    for s in (0, 1):
        g = 1 - 2 * s
        w = V(0.30 + 0.05 * S(4 * t + 0.5 * s), 0.12 * g, 0.12 + 0.03 * K(4 * t + 0.5 * s))
        e = V(0.20, 0.52 + 0.06 * g, 0.36)
        p.hand[s] = (w * (1 - k) + e * k, V(0.35, 0, -0.95), V(0.3, -0.9 * g, 0.1))
        p.elbow[s] = V(-0.5, 0.8 * g, 0.3)
    p.open = [0.3, 0.3]
    return p


a = walking(1.35, lean=4, chest=10)
for i, p in enumerate(a):                       # sows, or throws corn to hens: a sheet or basket on the left arm, the right hand strews in an arc
    t = i / N
    u = 0.5 - 0.5 * K(t)
    p.head = V(-10 + 14 * u, 10, 0)
    c, r = chest_point(p, V(0.21, 0.13, 1.06))
    p.hand[0] = (c, r @ V(0.5, -0.85, 0.1), r @ V(0.2, 0.3, 0.9))
    y = 30 - 95 * u
    c2, r = chest_point(p, V(-0.012, -0.18, 1.405))
    p.hand[1] = (c2 + rot(y) @ V(0.30 + 0.20 * u, 0, -0.28 + 0.08 * u), rot(y) @ V(0.9, 0, -0.3), V(0, 0.2, 1))
    p.elbow = [V(-0.6, 0.8, -0.6), V(-0.3, -0.8, -0.8)]
    p.prop, p.propr = c + r @ V(0.02, -0.02, -0.05), r
    p.open = [0.4, 0.7]
add('Sow', a, 1.25, 1.35)


@move('DrawWater', 2.2)
def _(t):                                       # turns the crank of a well: its axle 0.50 m ahead at 0.98 m
    p = free(Pose())
    a = -TAU * t
    plant(p, 0, 0.16, 0.16, yaw=6), plant(p, 1, -0.16, -0.16, yaw=-16)
    p.hips, p.hipr, p.spine = V(0.02 * math.cos(a), 0, 0.91 + 0.015 * math.sin(a)), rot(-4, 8 - 4 * math.sin(a)), V(-3 * math.cos(a), 14 - 8 * math.sin(a), 0)
    p.head = V(0, 10, 0)
    c = V(0.46 + 0.19 * math.cos(a), 0, 0.98 + 0.19 * math.sin(a))
    p.hand = [(c + V(-0.075, 0.07, 0.03), V(0.85, -0.2, -0.35), V(0.1, -0.95, 0.1)), (c + V(-0.075, -0.07, 0.03), V(0.85, 0.2, -0.35), V(0.1, 0.95, 0.1))]
    p.elbow = [V(-0.3, 0.9, -0.7), V(-0.3, -0.9, -0.7)]
    p.open = [0.0, 0.0]
    return p


@move('Sweep', 1.8)
def _(t):
    p = free(stand(0.3 * S(t)))
    y = 24 * S(t)
    p.hipr, p.spine, p.head = rot(-0.2 * y, 5), V(-0.5 * y, 14, 0), V(-0.3 * y, 22, 0)
    p.prop, p.propr = V(0.24, 0.02, 1.18), rot(-10 - y) @ rot(0, 62)
    p.onprop = [True, True]
    p.hold = [(V(0.0, 0, 0), V(-1, 0, 0), V(0, -0.3, 1)), (V(0.36, 0, 0), V(1, 0, 0), V(0, 0.4, 0.9))]
    p.elbow = [V(-0.4, 1, -0.2), V(-0.7, -0.8, -0.4)]
    return p


@move('MilkCow', 1.6)
def _(t):                                       # on a low stool, the head against the flank 0.45 m ahead, both hands by turns
    p = free(Pose())
    p.hips, p.hipr, p.spine = V(-0.08, 0, 0.36), rot(0, 14), V(0, 30, 0)
    p.head = V(-24, 34, 0)
    plant(p, 0, 0.30, 0.22, yaw=18), plant(p, 1, 0.26, -0.22, yaw=-18)
    p.knee = [V(0.6, 0.7, 0.7), V(0.6, -0.7, 0.7)]
    p.hand = [(V(0.38, 0.06, 0.50 - 0.03 * S(t)), V(0.75, 0, 0.45), V(-0.3, -0.9, 0.3)), (V(0.40, -0.06, 0.50 + 0.03 * S(t)), V(0.75, 0, 0.45), V(-0.3, 0.9, 0.3))]
    p.elbow = [V(-0.3, 0.9, -0.5), V(-0.3, -0.9, -0.5)]
    p.open = [0.1, 0.1]
    return p


@move('Trade', 6.0)
def _(t):                                       # behind a stall or before it: shows something, offers, takes it back
    p = free(stand(0.2 * S(t)))
    k = float(smooth(0.10, 0.22, t) * smooth(0.60, 0.48, t))
    p.spine = p.spine + V(3 * S(t), 5 + 5 * k, 0)
    p.head = V(8 * S(t), 6 + 4 * S(3 * t), 4 * S(2 * t))
    p.hand = [(V(0.26, 0.15, 0.99), V(0.8, -0.4, -0.2), V(0.2, 0.3, 0.9)), (V(0.25 + 0.20 * k, -0.12, 1.02 + 0.10 * k), V(0.85, 0.2, 0.0), V(0.0, -0.3 + 0.5 * k, 1))]
    p.elbow = [V(-0.6, 0.8, -0.8), V(-0.6, -0.8, -0.8)]
    p.open = [0.6, 0.6]
    return p


a = walking(1.40, lean=3)
for i, p in enumerate(a):                       # behind the cattle with a switch, lifts it now and then
    t = i / N
    c, r = chest_point(p, V(0.24, -0.24, 1.12 + 0.12 * max(0, S(t))))
    p.hand[1] = (c, r @ V(0.75, 0.1, 0.35), r @ V(-0.2, 0.3, 0.9))
    p.elbow[1] = V(-0.6, -0.8, -0.6)
    p.prop, p.propr = c + r @ V(0.07, 0, 0.03), r @ rot(0, -28 + 14 * S(t))
    p.open = [0.35, 0.0]
arms(a, (0,), 18, 3, 20)
add('Drove', a, 1.10, 1.40)


# ---- The roads of September ----
a = walking(1.25, lean=13, crouch=0.02, sway=0.026, duty=0.63, ahead=0.33)
for i, p in enumerate(a):                       # a bundle on the back, held by its knot over the shoulder; the other hand carries a case
    t = i / N
    p.head = V(5 * S(t), 6, 0)
    c, r = chest_point(p, V(0.115, -0.085, 1.42))
    p.hand[1] = (c, r @ unit(V(-0.35, 0.25, 0.9)), r @ V(-0.5, -0.6, 0.6))
    p.elbow[1] = V(0.3, -0.7, -1)
    c, r = chest_point(p, SHOULDER)
    p.hand[0] = (c + V(0.02 + 0.03 * S(t), 0.05, -0.53), V(0, 0.02, -1), V(1, 0, 0))
    p.elbow[0] = V(-1, 0.3, 0)
    p.prop_on, p.prop = CHEST, V(-0.27, -0.02, 1.27)
    p.open = [0.0, 0.0]
add('CarryBundle', a, 1.20, 1.25)

a = walking(1.20, lean=2, sway=0.026, duty=0.63, ahead=0.32)
for i, p in enumerate(a):                       # a small child on the left arm
    t = i / N
    p.spine = p.spine + V(-6, -4, -5)
    p.head = V(14, 6, 6)
    c, r = chest_point(p, V(0.21, 0.16, 1.10))
    p.hand[0] = (c, r @ V(0.35, -0.95, 0.05), r @ V(0.2, 0.2, 0.95))
    c2, r = chest_point(p, V(0.25, 0.02, 1.26))
    p.hand[1] = (c2, r @ V(0.35, 0.9, 0.15), r @ V(-0.2, 0.2, 0.95))
    p.elbow = [V(-0.7, 0.8, -0.6), V(-0.3, -0.9, -0.7)]
    p.prop, p.propr = c + r @ V(0.015, 0.02, 0.17), r @ rot(-70)
    p.open = [0.7, 0.8]
add('CarryChild', a, 1.15, 1.20)

a = walking(1.25, lean=15, duty=0.64, ahead=0.31, crouch=0.02)
for i, p in enumerate(a):                       # behind a handcart, pram or loaded bicycle: the bar 0.46 m ahead at 0.98 m
    t = i / N
    p.head = V(6 * S(t), 4, 0)
    for s in (0, 1):
        g = 1 - 2 * s
        p.hand[s] = (V(0.375, 0.20 * g, 1.005), V(0.9, -0.05 * g, -0.25), V(0.05, -1 * g, 0.1))
        p.elbow[s] = V(-0.7, 0.6 * g, -0.6)
    p.prop, p.propr = V(0.46, 0, 0), np.eye(3)
    p.open = [0.0, 0.0]
add('PushCart', a, 1.20, 1.25)

a = walking(1.20, lean=17, duty=0.65, ahead=0.30, crouch=0.03)
for i, p in enumerate(a):                       # between the shafts of a handcart, pulls it behind him: the bar at his back, 0.80 m high
    t = i / N
    p.head = V(5 * S(t), 10, 0)
    for s in (0, 1):
        g = 1 - 2 * s
        p.hand[s] = (V(-0.14, 0.29 * g, 0.86), V(-0.15, 0, -1), V(1, 0, 0))
        p.elbow[s] = V(-1, 0.3 * g, 0.2)
    p.prop, p.propr = V(-0.14, 0, 0), rot(180)
    p.open = [0.0, 0.0]
add('PullCart', a, 1.25, 1.20)

a = walking(1.30, lean=6, sway=0.018, apart=0.07)
for i, p in enumerate(a):                       # wheels a bicycle at his right: its origin 0.10 m ahead and 0.42 m to the right of his; the left hand on the bar, the right on the saddle
    t = i / N
    p.spine = p.spine + V(-10, 2, 0)
    p.head = V(8 * S(t), 3, 0)
    p.hand = [(V(0.205, -0.148, 1.063), V(0.35, 0.36, -0.86), V(0.9, 0, 0.36)), (V(-0.14, -0.385, 0.985), V(0.6, -0.3, -0.35), V(0.4, 0.8, 0.0))]
    p.elbow = [V(-0.5, 0.7, -0.7), V(-0.9, -0.5, 0.2)]
    p.open = [0.0, 0.6]
add('PushBike', a, 1.15, 1.30)
MOVES['PushBike'][0].more = {'with': 'Bicycle', 'place': [0.10, -0.42, 0, 0]}

a = walking(1.25, lean=3, sway=0.018)
for i, p in enumerate(a):                       # a child led by the hand: the right one, held up
    t = i / N
    c, r = chest_point(p, SHOULDER * V(1, -1, 1))
    p.hand[1] = (c + V(0.06 + 0.02 * S(t), -0.17, 0.40), V(0.05, -0.2, 1), V(0.8, 0.3, 0))
    p.elbow[1] = V(-0.4, -0.8, -0.2)
    p.head = V(-10 + 8 * S(t), -8, 0)
    p.open = [0.4, 0.2]
arms(a, (0,), 20, 3, 22)
add('ChildLed', a, 0.95, 1.25)

a = running(lean=20, crouch=0.02, metres=2.1)
for i, p in enumerate(a):                       # runs for shelter, one arm over the head
    t = i / N
    free(p)
    p.head = V(-8 + 10 * S(t), 16, 0)
    r, at = solve(p)
    top = at[HEAD] + r[HEAD] @ (V(0.03, -0.02, 1.80) - JOINT[HEAD])
    p.hand[1] = (top + V(0.03, -0.11, 0.0), r[HEAD] @ V(-0.2, 0.95, 0.15), r[HEAD] @ V(-0.9, -0.2, 0.2))
    p.elbow[1] = V(0.5, -1, 0.1)
    p.open = [0.5, 0.9]
arms(a, (0,), 34, 0, 60)
add('RunShelter', a, 0.72, 2.1)


def huddled(t, over=0.0):
    """Down on the knees, bent, the arms about the head, or about somebody."""
    p = free(Pose())
    b = 0.8 * S(3 * t)
    p.hips, p.hipr, p.spine = V(-0.30, 0, 0.30), rot(0, 44), V(0, 44 + b, 0)
    for s in (0, 1):
        g = 1 - 2 * s
        plant(p, s, -0.48, 0.12 * g, pitch=80, yaw=6 * g, on='ball')
        p.knee[s] = V(1, 0.15 * g, -0.6)
    p.head = V(8, 96 + b, 0)
    r, at = solve(p)
    for s in (0, 1):
        g = 1 - 2 * s
        c = at[HEAD] + r[HEAD] @ (V(-0.10, 0.075 * g, 1.70) - JOINT[HEAD])
        p.hand[s] = (c + r[HEAD] @ V(0.03, 0.02 * g, 0.03), r[HEAD] @ V(-0.75, -0.45 * g, -0.1), r[HEAD] @ V(0.2, -0.5 * g, 0.9))
        p.elbow[s] = V(0.8, 0.8 * g, -0.4)
    p.open = [0.9, 0.9]
    return p


MOVES['Huddle'] = [Move([huddled(i / N) for i in range(N)], 4.0)]


@move('Shield', 4.0)
def _(t):                                       # kneels over a child and holds it; the child plays Huddle 0.35 m before her
    p = huddled(t)
    p.hips, p.hipr, p.spine, p.head = V(-0.16, 0, 0.42), rot(0, 30), V(0, 40, 0), V(12 * S(t), 58, 0)
    for s in (0, 1):
        g = 1 - 2 * s
        p.hand[s] = (V(0.46, 0.13 * g, 0.42 + 0.05 * s), V(0.35, -0.9 * g, -0.2), V(0.2, 0.2 * g, 0.9))
        p.elbow[s] = V(-0.1, 1.0 * g, -0.2)
    return p


@move('LookSky', 7.0)
def _(t):                                       # stands still and searches the sky, a hand over the eyes
    p = free(stand(0.2))
    y = 40 * S(t)
    p.spine = p.spine + V(y * 0.35, -9, 0)
    p.head = V(y, -30 + 5 * S(2 * t), 0)
    r, at = solve(p)
    c = at[HEAD] + r[HEAD] @ (V(0.115, -0.045, 1.705) - JOINT[HEAD])
    p.hand[1] = (c + r[HEAD] @ V(0.02, -0.10, 0.02), r[HEAD] @ V(-0.05, 1, 0.05), r[HEAD] @ V(0.95, 0, 0.25))
    p.elbow[1] = r[CHEST] @ V(0.4, -1, -0.3)
    swing(p, 0, 3, 12)
    p.open = [0.4, 0.9]
    return p


@move('SitWait', 9.0)
def _(t):                                       # sits on a case or bundle 0.38 m high by the road, elbows on the knees
    p = free(Pose())
    p.hips, p.hipr, p.spine = V(-0.08, 0, 0.47), rot(0, 8), V(3 * S(t), 32 + S(2 * t), 0)
    plant(p, 0, 0.30, 0.15, yaw=10), plant(p, 1, 0.24, -0.15, yaw=-12)
    p.knee = [V(0.7, 0.2, 0.7), V(0.7, -0.2, 0.7)]
    p.head = V(12 * S(t), 24 - 12 * float(smooth(0.4, 0.5, t) * smooth(0.8, 0.7, t)), 0)
    p.hand = [(V(0.33, 0.035, 0.50), V(0.75, -0.55, -0.3), V(0.4, 0.4, 0.8)), (V(0.32, -0.045, 0.49), V(0.75, 0.55, -0.3), V(0.4, -0.4, 0.8))]
    p.elbow = [V(-0.2, 0.9, -0.5), V(-0.2, -0.9, -0.5)]
    p.open = [0.4, 0.4]
    return p


@move('SitWait', 8.0)
def _(t):                                       # holds a sleeping child in the lap, rocks a little
    p = free(Pose())
    b = 2.0 * S(2 * t)
    p.hips, p.hipr, p.spine = V(-0.08, 0, 0.47), rot(0, 2), V(0, 14 + b, 2 * S(t))
    plant(p, 0, 0.32, 0.13, yaw=8), plant(p, 1, 0.30, -0.13, yaw=-8)
    p.knee = [V(0.7, 0.1, 0.7), V(0.7, -0.1, 0.7)]
    p.head = V(14, 26, 8)
    c = V(0.24, 0.06, 0.70)
    p.hand = [(c + V(-0.03, 0.12, 0.0), V(0.35, -0.9, 0.0), V(0.2, 0.2, 0.9)), (c + V(0.0, -0.14, -0.04), V(0.4, 0.9, 0.0), V(0.2, -0.2, 0.9))]
    p.elbow = [V(-0.5, 1, -0.5), V(-0.5, -1, -0.5)]
    p.prop, p.propr = c + V(0.0, 0.02, 0.06), rot(-80) @ rot(0, -50)
    p.open = [0.8, 0.8]
    return p


a = running(lean=12, metres=1.7, lift=0.16, hop=0.06)
for i, p in enumerate(a):                       # a child at play
    free(p)
    p.head = V(14 * S(i / N), 0, 0)
arms(a, (0, 1), 40, 4, 60)
add('Play', a, 0.62, 1.7)
