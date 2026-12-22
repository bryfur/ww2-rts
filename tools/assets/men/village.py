"""More work of the village, for docs/villages.md: behind the plough, threshing, raking, sheaves, potatoes with the fork, prayer and greeting. Loaded after crews.py."""
import math
import numpy as np
from kit import V, unit, smooth, TAU
from skel import *
from moves import MOVES, Move, N, S, K, move, plant, stand, kneeling, chest_point, about, arms, add
from fight import between, pose
from work import free, walking


def upright(d, side=V(0, 1, 0)):
    """The turn that lays z of a tool along d."""
    d = unit(d)
    x = unit(np.cross(side, d))
    return np.stack([x, unit(np.cross(d, x)), d], 1)


a = walking(1.30, lean=12, duty=0.65, ahead=0.32, crouch=0.02, sway=0.028)
for i, p in enumerate(a):                       # both hands on the plough's handles 0.42 m ahead at 0.92 m; the horse walks 3.4 m before him (HorsePull); Prop_Plough
    t = i / N
    p.head = V(4 * S(t), 14, 0)
    w = 0.012 * S(2 * t)
    p.hand = [(V(0.36, 0.25, 0.945 + w), V(0.85, 0.0, -0.35), V(0.1, -1, 0.1)), (V(0.36, -0.25, 0.945 - w), V(0.85, 0.0, -0.35), V(0.1, 1, 0.1))]
    p.elbow = [V(-0.7, 0.7, -0.5), V(-0.7, -0.7, -0.5)]
    p.prop, p.propr = V(0.42, 0, 0), rot(1.2 * S(t), 0, 1.0 * S(2 * t))
    p.open = [0.0, 0.0]
add('Plough', a, 1.30 * 1.25 / 1.60, 1.30)      # as many seconds a metre as HorsePull before him


@move('Flail', 1.7)
def _(t):                                       # threshes: the staff goes up, the swipple comes down on the sheaf 1.3 m ahead; Prop_Flail
    p = free(Pose())
    u = float(smooth(0.05, 0.50, t) * (1 - smooth(0.56, 0.74, t)))
    plant(p, 0, 0.18, 0.17, yaw=8), plant(p, 1, -0.16, -0.16, yaw=-16)
    p.hips, p.hipr, p.spine = V(0, 0, 0.90 + 0.03 * u), rot(-4 * u, 14 - 8 * u), V(-6 * u, 22 - 18 * u, 0)
    p.head = V(0, 20 - 8 * u, 0)
    e = math.radians(-24 + 92 * u)              # how steep the staff stands
    d = V(math.cos(e), -0.05, math.sin(e))
    c = V(0.34 - 0.06 * u, -0.02, 0.98 + 0.40 * u)
    p.prop, p.propr = c, upright(d)
    p.hand = [(c + d * 0.30, V(0.7, -0.6, 0.1), V(0.3, 0.1, 1)), (c - d * 0.10, V(0.7, 0.6, 0.1), V(0.3, -0.1, 1))]
    p.elbow = [V(-0.3, 1, -0.5), V(-0.4, -1, -0.4)]
    p.open = [0.0, 0.0]
    return p


@move('Rake', 2.4)
def _(t):                                       # draws hay or straw towards him with a wooden rake, its head 1.6 m ahead at the ground; Prop_Rake
    p = free(Pose())
    k = 0.5 + 0.5 * K(t)                        # 1: reached out
    up = max(0.0, -S(t))
    plant(p, 0, 0.16, 0.15, yaw=8), plant(p, 1, -0.16, -0.16, yaw=-18)
    p.hips, p.hipr, p.spine = V(0.03 * k, 0, 0.92), rot(-6, 8 + 10 * k), V(-10 + 6 * k, 14 + 8 * k, 0)
    p.head = V(6, 20, 0)
    tip = V(1.05 + 0.55 * k, 0.05, 0.03 + 0.16 * up)
    c = V(0.20 + 0.16 * k, -0.10, 1.02)
    d = unit(tip - c)
    p.prop, p.propr = tip, upright(-d)
    p.hand = [(c + d * 0.34, V(0.6, -0.7, 0.0), V(0.4, 0.2, 0.9)), (c - d * 0.16, V(0.6, 0.7, 0.0), V(0.4, -0.2, 0.9))]
    p.elbow = [V(-0.3, 1, -0.6), V(-0.5, -1, -0.3)]
    p.open = [0.0, 0.0]
    return p


@move('BindSheaf', 4.2)
def _(t):                                       # bent over a sheaf at the ground 0.45 m ahead, gathers it, twists the band, sets it up; Prop_Sheaf
    p = free(Pose())
    u = float(smooth(0.55, 0.75, t) * smooth(1.0, 0.90, t))
    plant(p, 0, 0.12, 0.19, yaw=10), plant(p, 1, -0.06, -0.19, yaw=-12)
    p.knee = [V(1, 0.3, 0), V(1, -0.3, 0)]
    p.hips, p.hipr, p.spine = V(-0.18 + 0.12 * u, 0, 0.70 + 0.18 * u), rot(0, 60 - 36 * u), V(0, 50 - 28 * u, 0)
    p.head = V(0, 60 - 34 * u, 0)
    c = V(0.35, 0, 0.20 + 0.33 * u)
    r = rot(90) @ rot(0, -86 * u)
    f = 0.10 * S(3 * t) * (1 - u)
    p.prop, p.propr = c, rot(90 * (1 - u)) @ rot(0, -84 * u)
    p.hand = [(c + V(0.0 + f, 0.17, 0.05), V(0.5, -0.5, -0.6), V(0.4, 0, 0.8)), (c + V(0.0 - f, -0.17, 0.05), V(0.5, 0.5, -0.6), V(0.4, 0, 0.8))]
    p.elbow = [V(-0.4, 1, 0), V(-0.4, -1, 0)]
    p.open = [0.4, 0.4]
    return p


@move('LiftPotatoes', 3.4)
def _(t):                                       # the fork goes in under the plant 0.55 m ahead, is pressed back, lifts and shakes; Prop_Fork
    p = free(Pose())
    a, b = float(smooth(0.05, 0.22, t)), float(smooth(0.35, 0.60, t) * smooth(1.0, 0.88, t))
    low = a * float(smooth(0.98, 0.70, t))
    plant(p, 0, 0.26, 0.12, yaw=6), plant(p, 1, -0.18, -0.16, yaw=-20)
    p.hips, p.hipr, p.spine = V(0.0 - 0.05 * b, 0, 0.88 - 0.04 * b), rot(-10, 22 + 10 * b), V(-8, 26 + 12 * b, 0)
    p.head = V(0, 24, 0)
    e = math.radians(18 + 16 * b)               # how far the handle is laid back
    d = V(-math.sin(e), 0.0, math.cos(e))
    foot = V(0.56 + 0.05 * b, -0.02, -0.14 * low + 0.10 * b + 0.010 * S(9 * t) * b)
    c = foot + d * 0.74
    p.prop, p.propr = foot, upright(d)
    p.hand = [(c, V(0.6, -0.7, -0.1), V(0.2, 0.2, 0.9)), (c + d * 0.30, V(0.6, 0.6, -0.4), V(0.0, 0.9, 0.3))]
    p.elbow = [V(-0.3, 1, -0.3), V(-0.6, -0.9, 0.1)]
    p.open = [0.0, 0.0]
    return p


@move('Pray', 9.0)
def _(t):                                       # stands with folded hands, the head bowed
    p = free(stand(0.1))
    p.hips, p.hipr, p.spine = V(0, 0, 0.95), rot(0, 2), V(0, 5 + 0.6 * S(3 * t), 0)
    plant(p, 0, 0, 0.09, yaw=10), plant(p, 1, 0, -0.09, yaw=-10)
    p.head = V(0, 26 + 2 * S(t), 0)
    c, r = chest_point(p, V(0.235, 0.0, 1.20))
    p.hand = [(c + r @ V(0, 0.022, 0), r @ unit(V(0.45, -0.35, 0.8)), r @ V(-0.8, 0.1, 0.5)), (c + r @ V(0, -0.022, 0), r @ unit(V(0.45, 0.35, 0.8)), r @ V(-0.8, -0.1, 0.5))]
    p.elbow = [V(-0.4, 0.8, -0.8), V(-0.4, -0.8, -0.8)]
    p.open = [0.1, 0.1]
    return p


@move('KneelPray', 9.0)
def _(t):                                       # on both knees before a cross
    p = free(Pose())
    p.hips, p.hipr, p.spine = V(-0.10, 0, 0.53), rot(0, 3), V(0, 6 + 0.6 * S(3 * t), 0)
    for s in (0, 1):
        g = 1 - 2 * s
        plant(p, s, -0.50, 0.11 * g, pitch=78, yaw=6 * g, on='ball')
        p.knee[s] = V(1, 0.12 * g, -0.5)
    p.head = V(0, 26 + 2 * S(t), 0)
    c, r = chest_point(p, V(0.235, 0.0, 1.22))
    p.hand = [(c + r @ V(0, 0.022, 0), r @ unit(V(0.45, -0.35, 0.8)), r @ V(-0.8, 0.1, 0.5)), (c + r @ V(0, -0.022, 0), r @ unit(V(0.45, 0.35, 0.8)), r @ V(-0.8, -0.1, 0.5))]
    p.elbow = [V(-0.4, 0.8, -0.8), V(-0.4, -0.8, -0.8)]
    p.open = [0.1, 0.1]
    return p


def greeting():
    a, b, c = (free(stand(0.2)) for _ in range(3))
    for p in (a, b, c):
        for s in (0, 1):
            g = 1 - 2 * s
            p.hand[s] = (V(0.03, 0.25 * g, 0.86), None, V(1, 0, 0))
            p.elbow[s] = V(-0.9, 0.4 * g, -0.3)
        p.open = [0.5, 0.4]
    b.hand[1] = (V(0.13, -0.09, 1.70), unit(V(0.0, 0.7, 0.6)), V(-0.3, 0, 0.9))
    b.elbow[1] = V(0.3, -1, -0.3)
    b.spine, b.head = V(0, 6, 0), V(0, 14, 0)
    return a, b, c


a, b, c = greeting()                            # a hand to the brim and a nod
between('Greet', 2.2, [(0, a), (0.26, b), (0.52, b), (0.82, c), (1, a)], 'StandEasy.1', 'StandEasy.1')
