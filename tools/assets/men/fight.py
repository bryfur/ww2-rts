"""How men change from one movement into another, and what they do under fire. Loaded by moves.py; every movement that is played once says in `more` where it begins and ends."""
import math
import numpy as np
from kit import V, unit, smooth, TAU
from skel import *
import moves as mv
from moves import MOVES, Move, N, S, K, move, keyed, plant, stand, kneeling, lying, lay_leg, prone_aim, shoulder, hold, sling, chest_point, swing, arms, add, marching, advancing, running, gait, aside, LEFT_AIM, LEFT_FORE, RIGHT_GRIP


def pose(name, i=0, k=0):
    """A pose of a movement that exists, as a copy: where a transition begins or ends, so that nothing jumps."""
    p = MOVES[name][k].poses
    return p[i % len(p)].copy()


def between(name, seconds, keys, from_, to, **more):
    keyed(name, seconds, keys)
    MOVES[name][-1].more = dict({'from': from_, 'to': to}, **more)


def shift(p, d):
    """The whole man moved over the ground."""
    p = p.copy()
    d = np.asarray(d, float)
    p.hips = p.hips + d
    for s in (0, 1):
        p.foot[s] = p.foot[s] + d
        w, f, t = p.hand[s]
        p.hand[s] = (w + d, f, t)
    if p.weapon_on < 0:
        p.weapon = p.weapon + d
    if p.prop is not None and p.prop_on < 0:
        p.prop = p.prop + d
    return p


# ---- Up and down ----
def low_ready():
    """Half way down on a knee."""
    p = kneeling(14)
    p.hips, p.hipr = V(-0.07, 0, 0.62), rot(-26, 8)
    plant(p, 1, -0.31, -0.19, pitch=50, yaw=-14, on='ball')
    c, r = chest_point(p, V(0.23, -0.09, 1.09))
    hold(p, c, 30, 16, 6)
    p.elbow = [V(-0.2, 0.6, -1), V(-0.6, -0.9, -0.5)]
    p.head = V(0, 3, 0)
    return p


def step_ahead():
    """A step forward with the left foot, rifle in both hands."""
    p = stand(0.2)
    plant(p, 0, 0.36, 0.12, yaw=-4), plant(p, 1, -0.31, -0.16, pitch=18, yaw=-14, on='ball')
    p.hips, p.hipr, p.spine = V(0.0, 0, 0.875), rot(-14, 5), V(6, 6, 0)
    c, r = chest_point(p, V(0.22, -0.09, 1.08))
    hold(p, c, 42, 22, 8)
    p.elbow = [V(-0.4, 0.7, -0.9), V(-0.9, -0.7, -0.4)]
    p.head = V(0, 3, 0)
    return p


between('KneelDown', 0.9, [(0, pose('Stand')), (0.38, step_ahead()), (0.70, low_ready()), (1, pose('Kneel', 0, 1))], 'Stand', 'Kneel')
between('KneelUp', 0.9, [(0, pose('Kneel', 0, 1)), (0.32, low_ready()), (0.66, step_ahead()), (1, pose('Stand'))], 'Kneel', 'Stand')


def all_fours(hand_down=True):
    """On both knees and the left hand, the rifle in the right: half way between kneeling and lying."""
    p = Pose()
    p.hips, p.hipr, p.spine = V(-0.52, 0.02, 0.42), rot(-10, 58), V(0, -2, 0)
    for s in (0, 1):
        g = 1 - 2 * s
        plant(p, s, -1.02 + 0.10 * s, 0.13 * g, pitch=76, yaw=8 * g, on='ball')
        p.knee[s] = V(1, 0.1 * g, -0.7)
    p.headr = rot(-4, 4)
    p.weapon, p.weaponr = V(0.26, -0.22, 0.20), about_(2, 4, 12)
    p.hold[1] = RIGHT_GRIP
    p.hand[0] = (V(0.10, 0.20, 0.09), V(0.75, -0.25, -0.35), V(0.2, -1, 0.1))
    p.open = [1.0, 0.0]
    p.elbow = [V(-0.4, 1, 0.1), V(-0.6, -1, 0.0)]
    return p


about_ = mv.about


def dive():
    """Falling forward out of a run: the left leg gives, the rifle's butt goes ahead to the ground."""
    p = Pose()
    p.hips, p.hipr, p.spine = V(0.02, 0, 0.56), rot(-12, 44), V(0, 10, 0)
    plant(p, 0, 0.22, 0.13, pitch=20, yaw=0, on='ball'), plant(p, 1, -0.62, -0.14, pitch=62, yaw=-10, on='ball')
    p.knee = [V(1, 0.1, 0.3), V(1, -0.2, -0.6)]
    p.headr = rot(-6, 8)
    p.weapon, p.weaponr = V(0.42, -0.16, 0.62), about_(20, 12, 10)
    p.hold[1] = RIGHT_GRIP
    p.hand[0] = (V(0.58, 0.20, 0.36), V(0.6, -0.1, -0.7), V(0.3, -1, 0.1))
    p.open = [1.0, 0.0]
    p.elbow = [V(-0.4, 1, 0.1), V(-0.6, -1, 0.0)]
    return p


between('KneelToProne', 1.0, [(0, pose('Kneel', 0, 1)), (0.45, all_fours()), (1, pose('Prone'))], 'Kneel', 'Prone')
between('ProneToKneel', 1.1, [(0, pose('Prone')), (0.50, all_fours()), (1, pose('Kneel', 0, 1))], 'Prone', 'Kneel')
# `metres`: his place goes on by so much while he throws himself down or jumps up, evenly between the shares `way0` and `way1` of the time.
between('GoProne', 1.0, [(0, pose('Run', 4)), (0.34, dive(), 'fall'), (0.58, shift(all_fours(), (0.16, 0, -0.06)), 'fall'), (1, pose('Prone'))], 'Run', 'Prone', metres=1.0, way0=0.0, way1=0.55)
between('GetUp', 1.1, [(0, pose('Prone')), (0.36, all_fours()), (0.66, shift(dive(), (-0.12, 0, 0.06))), (1, pose('Run', 4))], 'Prone', 'Run', metres=0.8, way0=0.52, way1=1.0)


# ---- On the spot ----
def turning(way):
    """A quarter turn: the head first, then the shoulders, the feet one after the other. way: 1 left, -1 right. The last pose is standing, turned by 90 degrees."""
    a = pose('Stand')
    keys = [(0, a)]
    for t, body, look, feet in ((0.22, 14, 52, (0, 0)), (0.45, 44, 80, (1, 0)), (0.72, 76, 90, (1, 1))):
        p = stand(0.2 * way)
        lead = 0 if way > 0 else 1              # the foot on the inside of the turn goes first
        for n, s in enumerate((lead, 1 - lead)):
            q = 90 * way * feet[n] if feet[n] else 0
            base = V(0.07, 0.125, 0) if s == 0 else V(-0.05, -0.115, 0)
            c = rot(q) @ base
            plant(p, s, c[0], c[1], pitch=0 if feet[n] or n == 0 and t < 0.3 else 0, yaw=q + (16 if s == 0 else -18))
            if t == 0.45 and n == 1 or t == 0.22 and n == 0:       # its heel comes off as the next moment begins
                plant(p, s, c[0], c[1], pitch=24, yaw=q + (16 if s == 0 else -18), on='ball')
            p.knee[s] = rot(body * way) @ V(1, 0.25 * (1 - 2 * s), 0)
        p.hipr, p.hips = rot(body * way, 3), V(0, 0, 0.945)
        p.spine, p.head = V(10 * way, 3, 0), V(look * way, 3, 0)
        c, r = chest_point(p, V(0.215, -0.085, 1.075))
        p.weapon, p.weaponr, p.weapon_on = c, rot(body * way + 10 * way) @ about_(52, 28, 10), -1
        p.hold = [LEFT_FORE, RIGHT_GRIP]
        p.elbow = [rot(body * way) @ V(-0.5, 0.8, -0.8), rot(body * way) @ V(-1, -0.6, -0.4)]
        keys.append((t, p))
    keys.append((1, turned(a, 90 * way)))
    return keys


def turned(p, yaw):
    """A pose turned about the place where the man stands."""
    p, r = p.copy(), rot(yaw)
    p.hips, p.hipr = r @ p.hips, r @ p.hipr
    p.head = p.head + V(yaw, 0, 0)
    for s in (0, 1):
        p.foot[s], p.footr[s] = r @ p.foot[s], p.footr[s] + V(yaw, 0, 0)
        p.knee[s], p.elbow[s] = r @ p.knee[s], r @ p.elbow[s]
        if p.footm[s] is not None:
            p.footm[s] = r @ p.footm[s]
        w, f, t = p.hand[s]
        p.hand[s] = (r @ w, None if f is None else r @ f, r @ t)
    if p.weapon_on < 0:
        p.weapon, p.weaponr = r @ p.weapon, r @ p.weaponr
    if p.prop is not None and p.prop_on < 0:
        p.prop, p.propr = r @ p.prop, r @ p.propr
    return p


between('TurnLeft', 0.9, turning(1), 'Stand', 'Stand', turn=90)
between('TurnRight', 0.9, turning(-1), 'Stand', 'Stand', turn=-90)


# ---- Under fire ----
def cower(p, much):
    """Head between the shoulders, back bent, knees soft."""
    p = p.copy()
    p.hips = p.hips - V(0.02, 0, 0.20 * much)
    p.hipr = p.hipr @ rot(0, 14 * much)
    p.spine = p.spine + V(0, 26 * much, 0)
    p.head = p.head + V(0, 22 * much, 0)
    p.shrug = [p.shrug[s] + V(0.02, -0.01, 0.035) * much for s in (0, 1)]
    if p.weapon_on < 0:
        c, r = chest_point(p, V(0.235, -0.10, 1.12))
        p.weapon = c
    return p


for k, much, side in ((0, 1.0, 8), (1, 0.7, -14)):      # sudden down, slow up; no two men the same
    a = pose('Stand')
    b = cower(a, much)
    b.head = b.head + V(side, 0, side * 0.4)
    c = cower(a, 0.55 * much)
    c.head = c.head + V(-side * 2, -8, 0)
    between('Duck', 1.5, [(0, a), (0.14, b, 'line'), (0.40, b), (0.70, c), (1, a)], 'Stand', 'Stand')


def flinching():
    a = pose('Prone')
    b = a.copy()
    b.hips = b.hips - V(0.03, 0, 0.015)
    b.spine = V(0, -4, 0)
    b.headr = rot(-10, 62, 14)
    b.shrug = [V(0.03, -0.02, 0.04), V(0.03, -0.02, 0.04)]
    prone_aim(b, 0, -5)
    c = a.copy()
    c.spine = V(0, -18, 0)
    c.headr = rot(16, 6, 4)
    prone_aim(c, 2, -2)
    between('Flinch', 1.7, [(0, a), (0.10, b, 'line'), (0.46, b), (0.72, c), (1, a)], 'Prone', 'Prone')


flinching()


def crawling(t):
    """Flat on the ground, elbow and knee by turns, the rifle held across before him: 0.70 m in a round."""
    p = Pose()
    u = K(t)                                    # 1: the left arm and the right knee are ahead
    p.hips, p.hipr = V(-0.60, 0.015 * S(t), 0.150), rot(9 * u, 83, 7 * u)
    p.spine = V(-16 * u, -20, 0)
    p.headr = rot(-3 * u, 12)
    for s in (0, 1):
        g = 1 - 2 * s
        w = -u * g                              # this side's knee: drawn up at 1
        b = 0.17 + 0.15 * w
        f = V(-1, 0.42 * g + 0.40 * g * max(0, w), 0)
        lay_leg(p, s, f, b, toes=V(-0.4, g, -0.10), knee=V(0.7, g, 0.0))
        r = 0.105 * u * g                       # this side's elbow: ahead at 1
        lift = 0.05 * max(0.0, -S(t) * g)
        p.hand[s] = (V(0.20 + r, 0.16 * g, 0.14 + lift), V(0.35, -0.90 * g, 0.05), V(0.9, 0.3 * g, 0.3))
        p.elbow[s] = V(-0.15 + r, 1.0 * g, -0.6)
    p.open = [0.0, 0.0]
    c = (p.hand[0][0] + p.hand[1][0]) / 2
    d = p.hand[0][0] - p.hand[1][0]
    y = math.degrees(math.atan2(d[1], d[0]))
    p.weapon, p.weaponr = c + about_(y) @ V(-0.17, 0, 0.06) + V(0.04, 0, 0), about_(y, 0, 80)
    return p


MOVES['Crawl'] = [Move([crawling(i / N) for i in range(N)], 1.7, 0.70)]

a = running(lean=32, crouch=0.05)
for i, p in enumerate(a):                       # back, bent low, the head turned over the shoulder now and then
    t = i / N
    p.head = V(-46 * float(smooth(0.15, 0.40, t) * smooth(0.95, 0.70, t)), 4, 0)
    swing(p, 1, 12 + 24 * K(t - 0.02), 34, 14)
    w, _f, th = p.hand[1]
    p.weaponr, p.weapon_on = about_(6 * S(t), 2 - 12 * K(t)), -1
    o = V(0.17, 0, 0.0)
    p.hold[1] = (o, V(1, 0, 0), V(0, 1, 0))
    p.weapon = w + V(0, CURL, -GRIP) - p.weaponr @ o
arms(a, (0,), 36, -2, 66)
add('RunBack', a, 0.74, 2.3)


# ---- The wounded ----  sober: he lies, he is helped
@move('Wounded', 5.0)
def _(t):                                       # on his back, propped on an elbow, a hand pressed to his side
    p = Pose()
    b = 0.010 * S(2 * t)
    p.hips, p.hipr, p.spine = V(-0.30, 0, 0.115), rot(0, -62), V(6, 10 + 60 * b, 0)
    p.headr = rot(12, -28 + 4 * S(t))
    p.hand = [(V(-0.24, 0.10, 0.34), V(0.5, -0.8, 0.1), V(0.6, 0.3, 0.7)), (V(-0.52, -0.42, 0.055), V(0.7, -0.4, -0.1), V(0.3, 0.9, 0.2))]
    p.elbow = [V(0.1, 1, 0.1), V(-0.8, -0.4, -0.6)]
    plant(p, 1, 0.20, -0.14, yaw=-10)
    p.knee[1] = V(0.1, -0.2, 1)
    lay_leg(p, 0, V(1, 0.16, 0), 0.02, toes=V(0.35, 0.7, 0.6), sole=V(1, 0.1, -0.2), knee=V(0, 0.5, 1))
    p.open = [0.8, 0.9]
    aside(p, -0.2, -0.95)
    return p


@move('Bandage', 4.0)
def _(t):                                       # kneels at the left side of the man of `Wounded`, played at the same place: his origin is 0.75 m to the left, facing him
    p = kneeling(28)
    p.hips, p.hipr, p.spine = V(-0.14, 0, 0.42), rot(-10, 14), V(4 * S(t), 30 + 2 * S(2 * t), 0)
    p.head = V(6 * S(t), 34, 0)
    p.hand = [(V(0.42, 0.10 + 0.05 * S(2 * t), 0.36), V(0.85, -0.2, -0.45), V(0.2, 0.2, 0.9)), (V(0.44 + 0.05 * K(2 * t), -0.12, 0.38 + 0.06 * max(0, S(2 * t))), V(0.85, 0.2, -0.45), V(0.2, -0.2, 0.9))]
    p.elbow = [V(-0.2, 1, -0.3), V(-0.2, -1, -0.3)]
    p.open = [0.6, 0.4]
    sling(p, 1)
    return p


MOVES['Bandage'][-1].more = {'with': 'Wounded', 'place': [-0.25, 0.80, 0, -90]}


def dragging(t):
    """Goes backwards, bent low, a fist in the collar of the man he pulls: 0.62 m in a round. He faces against the way."""
    p = Pose()
    duty = 0.66
    for s in (0, 1):
        u = (t + 0.5 * s) % 1
        g = 1 - 2 * s
        if u < duty:
            x, z = -0.24 + 0.62 * u, 0.0        # the ground runs ahead under him, since he goes backwards
        else:
            w = (u - duty) / (1 - duty)
            x, z = -0.24 + 0.62 * duty * (1 - float(smooth(0, 1, w))), 0.05 * math.sin(math.pi * w)
        plant(p, s, x, 0.13 * g, z=z)
        p.knee[s] = V(1, 0.3 * g, 0)
    p.hips, p.hipr, p.spine = V(-0.12, 0.012 * S(t), 0.62), rot(-6, 40, 2 * S(t)), V(-6, 36, 0)
    p.head = V(-30 + 14 * S(t), 10, 0)
    p.hand = [(V(0.36, 0.09, 0.36), V(0.35, -0.1, -0.95), V(0.2, -1, 0)), (V(0.37, -0.10, 0.36), V(0.35, 0.1, -0.95), V(0.2, 1, 0))]
    p.elbow = [V(-0.6, 0.8, 0.0), V(-0.6, -0.8, 0.0)]
    p.open = [0.0, 0.0]
    sling(p, 1)
    return p


MOVES['DragWounded'] = [Move([dragging(i / N) for i in range(N)], 1.3, 0.62)]
MOVES['DragWounded'][0].more = {'with': 'Dragged', 'back': 1}


def dragged(t):
    """The man he pulls, from the same origin: on his back, his head at the other's feet, his legs trailing."""
    p = Pose()
    b = 0.008 * S(2 * t)
    p.hips, p.spine = V(1.14, 0, 0.125 + b), V(0, 10, 3 * S(t))
    p.hipr = np.array([[0.27, 0, -0.963], [0, 1, 0], [0.963, 0, 0.27]])
    p.headr = np.array([[0.45, 0, -0.893], [0, 1, 0], [0.893, 0, 0.45]]) @ rot(10 * S(t))
    for s in (0, 1):
        g = 1 - 2 * s
        lay_leg(p, s, V(1, 0.10 * g + 0.02 * S(t), 0), 0.02 + 0.05 * s, toes=V(0.4, 0.7 * g, 0.6), sole=V(1, 0, -0.2), knee=V(0, 0.4 * g, 1))
        p.hand[s] = (V(1.02 + 0.10 * s, 0.40 * g, 0.07), V(1, 0.2 * g, -0.1), V(0, -0.3 * g, 1))
        p.elbow[s] = V(0, g, 0.0)
    p.open = [0.8, 0.8]
    p.weapon = V(0, 0, -3)
    return p


MOVES['Dragged'] = [Move([dragged(i / N) for i in range(N)], 1.3, 0.62)]
MOVES['Dragged'][0].more = {'back': 1}

a = marching(metres=1.05, lean=10, crouch=0.03, duty=0.64, ahead=0.30, sway=0.03, tip=5)
for i, p in enumerate(a):                       # hurt in the right leg: a short step on it, the rifle as a stick
    t = i / N
    k = float(smooth(0.42, 0.58, t) * smooth(1.0, 0.86, t))
    p.hips[2] -= 0.025 * k
    p.hipr = p.hipr @ rot(0, 5 * k, 7 * k)
    p.spine = p.spine + V(0, 6 * k, -8 * k)
    p.head = V(4 * S(t), 14, 0)
    x = 0.30 - 1.05 * ((t - 0.45) % 1) if (t - 0.45) % 1 < 0.55 else -0.28 + 0.58 * (((t - 0.45) % 1) - 0.55) / 0.45
    z = 0.0 if (t - 0.45) % 1 < 0.55 else 0.07 * math.sin(math.pi * (((t - 0.45) % 1) - 0.55) / 0.45)
    p.weapon, p.weaponr = V(x, -0.32, 0.322 + z), frame(unit(V(0.16 - 0.35 * x, 0.10, 1)), V(0, 1, 0))
    p.hold[1] = (V(0.62, 0, 0.02), V(1, 0, 0), unit(V(0, 0.75, 0.66)))
    p.elbow[1] = V(-0.6, -0.7, -0.4)
arms(a, (0,), 14, 6, 30)
add('Limp', a, 1.35, 1.05)


# ---- When the shot falls ----  `kick`: the share of the movement at which the round leaves (or, for a loader, is home), so that picture and sound meet
for name, kicks in dict(FireStand=(0.30,), FireKneel=(0.30, 0.18), FireProne=(0.30, 0.15), FireLmg=(0.05,), FirePistol=(0.20,), Throw=(0.61,), Load=(0.52, 0.52), LoadLow=(0.46,), LoadHigh=(0.52,), LoadUp=(0.52,)).items():
    for m, k in zip(MOVES[name], kicks):
        m.more['kick'] = k


# ---- Machine gun on its mount and mortar ----  measured from a-guns' models: the places are crew_1 and crew_2 of the machine guns; for the mortar 0.50 m before the muzzle, looking at it
def burst(t):
    return float(0.05 < t < 0.36 or 0.54 < t < 0.74)


@move('HmgFire', 3.0)
def _(t):                                       # the gunner sits behind the gun, the grip 0.44 m ahead at 0.47 m
    p = Pose()
    b = burst(t)
    j = b * 0.006 * (-1) ** int(t * N)
    p.hips, p.hipr, p.spine = V(-0.17 - abs(j), 0, 0.125), rot(0, -4), V(0.6 * S(t) + j * 60, 30, 0)
    p.head = V(0, 7, 5)
    for s in (0, 1):
        g = 1 - 2 * s
        plant(p, s, 0.42, 0.33 * g, yaw=20 * g)
        p.knee[s] = V(0.3, 0.45 * g, 1)
    p.hand = [(V(0.33 + j, 0.075, 0.50), V(0.9, -0.3, 0.1), V(0.1, -0.2, 1)), (V(0.345 + j, -0.075, 0.45), V(0.95, 0.25, 0.0), V(0.2, 0.2, 1))]
    p.elbow = [V(-0.2, 0.9, -0.7), V(-0.2, -0.9, -0.7)]
    p.open = [0.0, 0.0]
    sling(p, 1)
    return p


@move('HmgFeed', 3.0)
def _(t):                                       # the second man kneels at its side and lets the belt run through his hands: the box 0.55 m ahead, a little to his left, at 0.56 m
    p = kneeling(22)
    b = burst(t)
    j = b * 0.012 * (-1) ** int(t * N)
    p.hips, p.hipr, p.spine = V(-0.13, 0, 0.40), rot(-10, 10), V(6, 28 + 3 * b, 0)
    p.head = V(-22 * (1 - b) * float(smooth(0.38, 0.46, t)), 12, 0)
    p.hand = [(V(0.42, 0.15, 0.545 + j), V(0.85, -0.3, 0.0), V(0.1, 0.2, 1)), (V(0.34, -0.03 - j, 0.50 + 0.5 * j), V(0.8, 0.35, 0.1), V(0.1, -0.3, 1))]
    p.elbow = [V(-0.2, 1, -0.3), V(-0.3, -1, -0.4)]
    p.open = [0.35, 0.25]
    sling(p, 1)
    return p


for name in ('HmgFire', 'HmgFeed'):
    MOVES[name][-1].more['kick'] = 0.05


def mortar_pose(kind):
    """The muzzle is 0.50 m ahead at 1.08 m, the tube leans away from him or across."""
    p = Pose()
    if kind == 'take':                          # stoops for a bomb at his right
        plant(p, 0, 0.14, 0.15, yaw=4), plant(p, 1, -0.10, -0.17, yaw=-34)
        p.hips, p.hipr, p.spine, p.head = V(-0.02, -0.04, 0.72), rot(-24, 26), V(-22, 30, 0), V(-46, 24, 0)
        c = V(0.22, -0.34, 0.44)
        hands = (V(-0.02, 0.11, 0.06), V(-0.06, -0.08, 0.02))
        way = unit(V(0.6, -0.5, 0.6))
    elif kind == 'over':                        # holds it over the muzzle, fins down
        plant(p, 0, 0.14, 0.15, yaw=4), plant(p, 1, -0.10, -0.15, yaw=-30)
        p.hips, p.hipr, p.spine, p.head = V(0.0, 0, 0.93), rot(-4, 4), V(-2, 8, 0), V(0, 12, 0)
        c = V(0.47, 0.0, 1.27)
        hands = (V(-0.035, 0.085, 0.0), V(-0.035, -0.085, 0.0))
        way = unit(V(0.12, 0, 1))
    p.prop, p.propr = c, frame(way, V(0, 1, 0))
    p.hand = [(c + hands[0], V(0.8, -0.5, 0.1), V(0.1, 0.1, 1)), (c + hands[1], V(0.8, 0.5, 0.1), V(0.1, -0.1, 1))]
    p.elbow = [V(-0.3, 0.9, -0.8), V(-0.4, -0.9, -0.7)]
    p.open = [0.25, 0.25]
    sling(p, 1)
    return p


def ducked(turn=1):
    """Turned away from the muzzle, bent, the hands over the ears."""
    p = Pose()
    plant(p, 0, 0.14, 0.15, yaw=4), plant(p, 1, -0.10, -0.15, yaw=-30)
    p.hips, p.hipr, p.spine = V(-0.10, -0.04, 0.70), rot(-26 * turn, 24), V(-18 * turn, 40, 0)
    p.head = V(-50 * turn, 44, 0)
    r, at = solve(p)
    for s in (0, 1):
        g = 1 - 2 * s
        ear = at[HEAD] + r[HEAD] @ (V(0.015, 0.115 * g, 1.625) - JOINT[HEAD])
        p.hand[s] = (ear - r[HEAD] @ V(0.03, 0, 0.09), r[HEAD] @ unit(V(0.2, 0, 1)), r[HEAD] @ V(1, 0, -0.2))
        p.elbow[s] = r[CHEST] @ V(0.6, 0.8 * g, -0.6)
    p.open = [0.9, 0.9]
    p.prop = V(0, 0, -3)
    sling(p, 1)
    return p


a, b, d = mortar_pose('take'), mortar_pose('over'), ducked()
let = b.copy()                                  # the bomb slides down: gone from the hands
let.prop, let.propr = V(0.47, 0, -3), b.propr
let.open = [0.9, 0.9]
keyed('MortarDrop', 4.6, [(0, a), (0.06, a), (0.34, b), (0.42, b), (0.44, let, 'line'), (0.52, d, 'line'), (0.66, d), (1, a)], loop=True)
MOVES['MortarDrop'][-1].more = {'kick': 0.50}
w = kneeling(16)                                # the man at the sight of the mortar: lays, covers his ears for each shot
w.hips, w.hipr, w.spine, w.head = V(-0.13, 0, 0.42), rot(-10, 8), V(0, 24, 0), V(0, 8, 5)
w.hand = [(V(0.40, 0.14, 0.62), V(0.9, 0, 0), V(0, -0.4, 1)), (V(0.36, -0.10, 0.66), V(0.9, 0.1, 0), V(0, 0.4, 1))]
w.elbow = [V(-0.3, 1, -0.5), V(-0.3, -1, -0.5)]
sling(w, 1)
e = w.copy()
e.hips, e.spine, e.head = V(-0.18, 0, 0.36), V(14, 44, 0), V(20, 48, 0)
r, at = solve(e)
for s in (0, 1):
    g = 1 - 2 * s
    ear = at[HEAD] + r[HEAD] @ (V(0.015, 0.115 * g, 1.625) - JOINT[HEAD])
    e.hand[s] = (ear - r[HEAD] @ V(0.03, 0, 0.09), r[HEAD] @ unit(V(0.2, 0, 1)), r[HEAD] @ V(1, 0, -0.2))
    e.elbow[s] = r[CHEST] @ V(0.6, 0.8 * g, -0.6)
e.open = [0.9, 0.9]
w2 = w.copy()
w2.hand[0] = (V(0.40, 0.14, 0.66), V(0.9, 0, 0), V(0, -0.4, 1))
keyed('MortarLay', 4.6, [(0, w), (0.18, w2), (0.36, w), (0.45, e), (0.62, e), (0.80, w), (1, w)], loop=True)
MOVES['MortarLay'][-1].more = {'kick': 0.50, 'with': 'MortarDrop'}
