"""Halts, the road, up and down from lorries and horses. Loaded after fight.py."""
import math
import numpy as np
from kit import V, unit, smooth, TAU
from skel import *
from moves import MOVES, Move, N, S, K, move, keyed, plant, stand, lying, lay_leg, hold, sling, on_strap, chest_point, swing, arms, add, marching, aside, SEAT, LEFT_AIM, LEFT_FORE, RIGHT_GRIP
from moves import about, rot, frame                     # noqa: F401
from fight import pose, between, shift, turned


# ---- Sitting down, setting off ----
def squat(hand=True):
    p = Pose()
    p.hips, p.hipr, p.spine = V(-0.20, 0, 0.42), rot(0, 26), V(0, 22, 0)
    plant(p, 0, 0.12, 0.14, yaw=12), plant(p, 1, 0.06, -0.15, yaw=-14)
    p.knee = [V(1, 0.3, 0.7), V(1, -0.3, 0.7)]
    p.head = V(0, 8, 0)
    p.hand = [(V(0.22, 0.20, 0.48), V(0.8, -0.3, -0.4), V(0.3, 0, 0.9)), (V(-0.42, -0.26, 0.09) if hand else V(0.22, -0.20, 0.48), V(-0.3, -0.5, -0.8) if hand else V(0.8, 0.3, -0.4), V(0.7, -0.6, 0.1) if hand else V(0.3, 0, 0.9))]
    p.elbow = [V(-0.4, 1, -0.4), V(-0.8, -0.8, 0.2)]
    p.open = [0.6, 0.9]
    aside(p, -0.1, -0.52)
    return p


between('SitDownGo', 1.6, [(0, pose('Talk', 0, 1)), (0.50, squat()), (1, pose('SitDown', 0, 1))], 'Talk.1', 'SitDown.1')
between('SitUp', 1.7, [(0, pose('SitDown', 0, 1)), (0.40, squat()), (0.62, squat(False)), (1, pose('Talk', 0, 1))], 'SitDown.1', 'Talk.1')

lean_on = pose('Stand', 0, 1)                   # the weight goes over the right leg, the left foot comes off
lean_on.hips = lean_on.hips + V(0.05, -0.03, -0.01)
lean_on.hipr = rot(4, 5, -2)
plant(lean_on, 0, 0.02, 0.12, pitch=34, yaw=10, on='ball')
between('StartMarch', 0.75, [(0, pose('Stand', 0, 1)), (0.45, lean_on), (1, pose('March', 0, 0))], 'Stand.1', 'March', metres=0.39, way0=0.40, way1=1.0)
halt = pose('Stand', 0, 1)
halt.hips = halt.hips + V(0.03, 0.02, -0.015)
plant(halt, 1, -0.16, -0.115, pitch=30, yaw=-14, on='ball')
between('StopMarch', 0.8, [(0, pose('March', 0, 0)), (0.55, halt), (1, pose('Stand', 0, 1))], 'March', 'Stand.1', metres=0.39, way0=0.0, way1=0.60)


# ---- On the road ----
a = marching(metres=1.30, lean=15, crouch=0.030, duty=0.63, ahead=0.34, sway=0.030, tip=4.5, chest=3, push=44, lift=0.028)
for i, p in enumerate(a):                       # at the end of a long day: bent under the pack, the thumbs in its straps, feet hardly lifted
    t = i / N
    p.head = V(3 * S(t), 24 + 2 * S(2 * t), 3 * S(t))
    sling(p, 1)
    for s in (0, 1):
        g = 1 - 2 * s
        c, r = chest_point(p, V(0.140, 0.105 * g, 1.27))
        p.hand[s] = (c, r @ unit(V(-0.1, -0.35 * g, 0.93)), r @ V(-0.2, 0.9 * g, 0.4))
        p.elbow[s] = r @ V(-0.1, 0.9 * g, -1)
    p.open = [0.1, 0.1]
add('MarchTired', a, 1.35, 1.30)

a = marching(metres=1.30, lean=2, duty=0.63, ahead=0.33, sway=0.016) + marching(metres=1.30, lean=2, duty=0.63, ahead=0.33, sway=0.016)
for i, p in enumerate(a):                       # a sentry paces: two rounds of steps, the head looks to one side, then to the other
    t = i / len(a)
    y = 52 * float(smooth(0.05, 0.18, t) * smooth(0.46, 0.34, t) - smooth(0.55, 0.68, t) * smooth(0.97, 0.85, t))
    p.head = V(y, 1, 0)
    p.spine = p.spine + V(y * 0.18, -2, 0)
    sling(p)
    on_strap(p)
    p.open = [0.35, -0.2]
    swing(p, 0, 2 + 14 * K(2 * t + 0.48), 14)
MOVES['SentryWalk'] = [Move(a, 2.9, 2.60)]


# ---- At halts ----
def on_the_ground(cross=True, lean=2, slump=24):
    p = Pose()
    if cross:
        p.hips, p.hipr, p.spine = V(-0.08, 0, 0.115), rot(0, lean), V(0, slump, 0)
        p.foot, p.footr = [V(0.17, -0.10, 0.045), V(0.30, 0.12, 0.045)], [V(-70, 0, -60), V(70, 0, 60)]
        p.knee = [V(0.3, 1, 0.15), V(0.3, -1, 0.15)]
    else:
        p.hips, p.hipr, p.spine = V(-0.10, 0, 0.115), rot(0, -12), V(0, slump + 8, 0)
        plant(p, 0, 0.40, 0.14, yaw=12), plant(p, 1, 0.34, -0.15, yaw=-12)
        p.knee = [V(0.2, 0.12, 1), V(0.2, -0.12, 1)]
    return p


@move('CleanRifle', 3.6)
def _(t):                                       # the rifle across the knees, a rag goes up and down the barrel, then he turns to the bolt
    p = on_the_ground(True, 2, 22)
    k = float(smooth(0.62, 0.70, t) * smooth(1.0, 0.92, t))
    u = 0.5 - 0.5 * K(3 * t / 0.62) if t < 0.62 else 0.0
    p.head = V(16 - 26 * k, 26, 0)
    p.weapon, p.weaponr = V(0.20, -0.18, 0.36), about(82, 6, 12)
    p.hold[0] = (V(0.40 + 0.20 * u * (1 - k), 0, 0.045), V(1, 0, 0), unit(V(0, 0.4, -0.9)))
    p.hold[1] = (V(0.05 * k, -0.045 * k, 0.050 * k), unit(V(0.45, 0, 0.9)), unit(V(0, 1, 0.15)))
    p.elbow = [V(-0.3, 1, -0.4), V(-0.5, -1, -0.4)]
    return p


@move('Mend', 3.0)
def _(t):                                       # sews something on his knees: the needle hand draws the thread out and comes back
    p = on_the_ground(True, 2, 27)
    p.head = V(4, 34, 0)
    u = float(smooth(0.12, 0.45, t) * smooth(0.95, 0.62, t))
    p.hand = [(V(0.23, 0.07, 0.30), V(0.6, -0.75, -0.1), V(0.4, 0.3, 0.8)), (V(0.24 + 0.06 * u, -0.05 - 0.26 * u, 0.33 + 0.20 * u), V(0.65, 0.65, 0.1), V(0.3, -0.3, 0.9))]
    p.elbow = [V(-0.2, 1, -0.5), V(-0.2, -1, -0.3)]
    p.open = [0.3, 0.2]
    aside(p, 0.0, 0.55, -4)
    return p


@move('Write', 5.0)
def _(t):                                       # a letter on the drawn-up knee; looks up now and then
    p = on_the_ground(False, slump=24)
    k = float(smooth(0.66, 0.74, t) * smooth(0.96, 0.88, t))
    p.head = V(-6 + 18 * k, 30 - 26 * k, 4)
    x = (5 * min(t / 0.66, 1)) % 1 if t < 0.66 else 0.0
    p.hand = [(V(0.24, 0.12, 0.475), V(0.75, -0.6, 0.05), V(0.3, 0.3, 0.9)), (V(0.25, -0.10 - 0.06 * x, 0.505), V(0.75, 0.55, -0.1), V(0.2, -0.3, 0.9))]
    p.elbow = [V(-0.3, 1, -0.4), V(-0.4, -1, -0.4)]
    p.open = [0.6, 0.15]
    aside(p, -0.1, -0.55)
    return p


@move('Wash', 4.0)
def _(t):                                       # bent over a trough or bucket 0.45 m ahead, its water at 0.62 m: scoops with both hands and rubs his face
    p = Pose()
    k = float(smooth(0.18, 0.36, t) * smooth(0.86, 0.70, t))
    plant(p, 0, 0.06, 0.17, yaw=14), plant(p, 1, -0.04, -0.17, yaw=-14)
    p.knee = [V(1, 0.3, 0), V(1, -0.3, 0)]
    p.hips, p.hipr, p.spine = V(-0.13, 0, 0.86), rot(0, 38 - 6 * k), V(0, 36 - 8 * k, 0)
    p.head = V(0, 62 - 8 * k, 0)
    c, r = chest_point(p, V(0.0, 0, 1.53))
    r2, at = solve(p)
    f = at[HEAD] + r2[HEAD] @ (V(0.125, 0, 1.615) - JOINT[HEAD])
    rub = 0.028 * S(7 * t) * k
    for s in (0, 1):
        g = 1 - 2 * s
        w = V(0.42, 0.075 * g, 0.62) + V(0.02 * S(4 * t), 0, 0)
        e = f + V(0.03, 0.055 * g, rub) - unit(V(0.1, -0.2 * g, 1)) * 0.09
        p.hand[s] = (w * (1 - k) + e * k, unit(V(0.55, -0.25 * g, -0.75) * (1 - k) + V(0.05, -0.2 * g, 1) * k), V(0.4, 0.9 * g, 0.2) * (1 - k) + V(-0.2, 1.0 * g, 0) * k)
        p.elbow[s] = V(-0.2, 1.0 * g, -0.5)
    p.open = [0.6, 0.6]
    p.weapon = V(0, 0, -3)
    return p


@move('Queue', 8.0)
def _(t):                                       # waits for his soup, the mess tin in the hand; shifts his weight, looks past the man before him
    p = stand(0.45 * S(t))
    y = 28 * float(smooth(0.25, 0.35, t) * smooth(0.60, 0.50, t))
    p.spine = p.spine + V(y * 0.2, 2, 5 * y / 28)
    p.head = V(y - 6, 3, 8 * y / 28)
    sling(p, 1)
    c = V(0.17, 0.16, 0.95 + 0.012 * S(2 * t))
    p.prop, p.propr = c, np.eye(3)
    p.hand[0] = (c + V(-0.03, 0.10, -0.045), V(0.45, -0.85, 0.05), V(0.2, 0.3, 0.9))
    p.elbow[0] = V(-0.6, 0.8, -0.8)
    swing(p, 1, 3 + 2 * S(t), 14)
    p.open = [0.0, 0.35]
    return p


@move('Sleep', 9.0)
def _(t):                                       # leans back on his pack, the cap over his eyes, hands on the belly; the pack is 0.30 m high behind him
    p = Pose()
    b = 0.012 * S(2 * t)
    p.hips, p.hipr, p.spine = V(-0.05, 0, 0.115), rot(0, -48), V(0, 12 + 70 * b, 0)
    p.headr = rot(10, 2 + 2 * S(2 * t), 10)
    lay_leg(p, 0, V(1, 0.16, 0), 0.02, toes=V(0.35, 0.7, 0.6), sole=V(1, 0.1, -0.2), knee=V(0, 0.5, 1))
    lay_leg(p, 1, V(1, -0.02, 0), 0.05, toes=V(0.45, -0.3, 0.7), sole=V(1, -0.1, -0.2), knee=V(0, -0.4, 1), z=0.13)
    p.hand = [(V(-0.05, 0.05, 0.31 + b), V(0.35, -0.9, -0.1), V(0.4, 0.2, 0.9)), (V(-0.08, -0.05, 0.345 + b), V(0.35, 0.9, -0.1), V(0.4, -0.2, 0.9))]
    p.elbow = [V(-0.5, 1, -0.3), V(-0.5, -1, -0.3)]
    p.open = [0.8, 0.8]
    aside(p, -0.2, -0.62)
    return p


# ---- On to a lorry and off again ----  the edge of its floor is 0.45 m before him, 1.00 m high; he ends standing on it, 0.95 m ahead of where he began
def climbing_up():
    a = stand(0)
    b = stand(0)                                # hands on the board, the left foot up on the step under it
    plant(b, 0, 0.36, 0.12, yaw=0, z=0.46), plant(b, 1, 0.04, -0.13, yaw=-8)
    b.hips, b.hipr, b.spine, b.head = V(0.05, 0.02, 0.92), rot(0, 14), V(0, 14, 0), V(0, -4, 0)
    b.hand = [(V(0.42, 0.24, 1.10), V(0.8, 0, -0.2), V(0, -1, 0.1)), (V(0.42, -0.24, 1.10), V(0.8, 0, -0.2), V(0, 1, 0.1))]
    b.elbow = [V(-0.6, 0.7, -0.6), V(-0.6, -0.7, -0.6)]
    c = stand(0)                                # up on the arms, the right knee on the floor
    plant(c, 0, 0.36, 0.12, pitch=30, yaw=0, on='ball', z=0.46)
    plant(c, 1, 0.40, -0.18, pitch=70, yaw=-6, on='ball', z=1.0)
    c.knee = [V(1, 0.1, 0.2), V(1, -0.2, -0.5)]
    c.hips, c.hipr, c.spine, c.head = V(0.40, -0.02, 1.38), rot(-4, 40), V(0, 18, 0), V(0, -2, 0)
    c.hand = [(V(0.86, 0.24, 1.09), V(0.8, 0, -0.5), V(0, -1, 0.1)), (V(0.86, -0.24, 1.09), V(0.8, 0, -0.5), V(0, 1, 0.1))]
    c.elbow = b.elbow
    e = stand(0)                                # the left foot follows, he rises
    plant(e, 0, 1.06, 0.13, yaw=4, z=1.0), plant(e, 1, 0.72, -0.14, pitch=26, yaw=-14, on='ball', z=1.0)
    e.hips, e.hipr, e.spine, e.head = V(0.88, 0, 1.76), rot(0, 26), V(0, 18, 0), V(0, 8, 0)
    e.hand = [(V(1.16, 0.22, 1.62), V(0.5, 0, -0.8), V(0.4, -0.9, 0)), (V(1.06, -0.24, 1.60), V(0.5, 0, -0.8), V(0.4, 0.9, 0))]
    e.elbow = [V(-0.8, 0.5, 0.1), V(-0.8, -0.5, 0.1)]
    f = shift(stand(0), (0.95, 0, 1.0))
    for p in (a, b, c, e, f):
        sling(p, 1)
        p.open = [0.7, 0.7]
    for p, o in ((a, V(0, 0, 0)), (f, V(0.95, 0, 1.0))):
        for s in (0, 1):
            p.hand[s] = (V(0.03, 0.25 * (1 - 2 * s), 0.90) + o, None, V(1, 0, 0))
    return a, b, c, e, f


a, b, c, e, f = climbing_up()
between('MountLorry', 2.8, [(0, a), (0.26, b), (0.36, b), (0.62, c), (0.82, e), (1, f)], 'Stand', 'Stand', up=1.0, ahead=0.95)


def jumping_down():
    """From the edge of the floor, 1.00 m high, a jump to the ground 1.05 m ahead."""
    z = V(0, 0, 1.0)
    a = shift(stand(0), z)
    b = stand(0)
    b.hips, b.hipr, b.spine, b.head = V(0.03, 0, 1.55), rot(0, 26), V(0, 26, 0), V(0, 20, 0)
    plant(b, 0, 0.0, 0.13, yaw=6, z=1.0), plant(b, 1, -0.04, -0.13, yaw=-6, z=1.0)
    b.hand = [(V(-0.12, 0.34, 1.52), None, V(1, 0, 0)), (V(-0.12, -0.34, 1.52), None, V(1, 0, 0))]
    c = stand(0)                                # in the air
    c.hips, c.hipr, c.spine, c.head = V(0.62, 0, 1.30), rot(0, 8), V(0, 14, 0), V(0, 16, 0)
    c.foot, c.footr = [V(0.76, 0.13, 0.46), V(0.60, -0.13, 0.52)], [V(6, 14, 0), V(-6, 22, 0)]
    c.hand = [(V(0.72, 0.46, 1.42), None, V(1, 0, 0)), (V(0.66, -0.46, 1.40), None, V(1, 0, 0))]
    d = stand(0)                                # lands in the knees
    d.hips, d.hipr, d.spine, d.head = V(0.94, 0, 0.60), rot(0, 32), V(0, 26, 0), V(0, 6, 0)
    plant(d, 0, 1.12, 0.14, yaw=8), plant(d, 1, 0.99, -0.14, yaw=-10)
    d.knee = [V(1, 0.3, 0.3), V(1, -0.3, 0.3)]
    d.hand = [(V(1.36, 0.28, 0.48), None, V(1, 0, 0)), (V(1.32, -0.30, 0.52), None, V(1, 0, 0))]
    f = shift(stand(0), (1.05, 0, 0))
    for p in (a, b, c, d, f):
        sling(p, 1)
        p.open = [0.6, 0.6]
        for s in (0, 1):
            p.elbow[s] = V(-0.8, 0.5 * (1 - 2 * s), -0.2)
    for p, o in ((a, z), (f, V(1.05, 0, 0))):
        for s in (0, 1):
            p.hand[s] = (V(0.03, 0.25 * (1 - 2 * s), 0.90) + o, None, V(1, 0, 0))
    return a, b, c, d, f


a, b, c, d, f = jumping_down()
between('LeaveLorry', 1.7, [(0, a), (0.30, b), (0.52, c, 'line'), (0.64, d, 'fall'), (0.72, d), (1, f)], 'Stand', 'Stand', up=-1.0, ahead=1.05, kick=0.64)


# ---- Into the saddle and out ----  the origin is the horse's; he stands at its left shoulder and ends as in Ride
def saddling():
    r = rot(-90)
    a = shift(turned(stand(0), -90), (0.10, 0.80, 0))
    b = turned(stand(0), -90)                   # the left foot in the stirrup, hands on mane and saddle
    b.hips, b.hipr, b.spine, b.head = V(0.02, 0.66, 0.96), rot(-80, 2), V(0, 10, 0), V(-80, 0, 0)
    b.foot, b.footr, b.knee = [V(0.12, 0.40, 0.82), V(0.02, 0.80, 0)], [V(-80, -6, 0), V(-95, 0, 0)], [V(0.4, 0.4, 1), V(0.2, -1, 0)]
    b.hand = [(V(0.42, 0.10, 1.66), V(0.3, -0.9, 0.2), V(0.8, 0.3, 0.3)), (V(-0.20, 0.22, 1.60), V(0.1, -0.95, 0.1), V(0.9, 0.1, 0.3))]
    c = turned(stand(0), -90)                   # stands in it, the right leg on its way over the croup
    c.hips, c.hipr, c.spine, c.head = V(0.02, 0.34, 1.70), rot(-52, 28), V(8, 12, 0), V(-20, 8, 0)
    c.foot, c.footr, c.knee = [V(0.12, 0.36, 0.835), V(-0.72, 0.10, 1.62)], [V(-30, -4, 0), V(-60, 60, 0)], [V(1, 0.4, 0), V(-0.4, 0.2, -1)]
    c.hand = [(V(0.44, 0.08, 1.70), V(0.3, -0.9, 0.1), V(0.8, 0.3, 0.3)), (V(0.14, -0.06, 1.62), V(0.5, -0.6, -0.6), V(0.8, 0.3, 0.3))]
    d = pose('Ride', 0, 1)                      # over it, about to sit down
    d.hips, d.hipr = V(-0.04, 0.03, SEAT + 0.22), rot(-10, 16)
    d.foot[1], d.footr[1], d.knee[1] = V(-0.12, -0.42, 0.95), V(-10, 10, 0), V(0.8, -0.6, 0)
    d.hand = [(V(0.42, 0.07, 1.74), V(0.6, -0.6, -0.4), V(0.4, 0.3, 0.9)), (V(0.36, -0.08, 1.72), V(0.6, 0.6, -0.4), V(0.4, -0.3, 0.9))]
    f = pose('Ride', 0, 1)
    for p in (a, b, c, d, f):
        sling(p, 1)
        p.open = [0.2, 0.2]
    for p in (b, c, d):
        p.elbow = [V(-0.3, 1, -0.6), V(-0.6, 0.2, -0.8)]
    for s in (0, 1):
        g = 1 - 2 * s
        a.hand[s] = (V(0.10, 0.80, 0) + r @ V(0.03, 0.25 * g, 0.90), None, r @ V(1, 0, 0))
        a.elbow[s] = r @ V(-0.8, 0.45 * g, -0.5)
    return a, b, c, d, f


a, b, c, d, f = saddling()
between('MountHorse', 2.6, [(0, a), (0.28, b), (0.40, b), (0.66, c), (0.84, d), (1, f)], 'Stand', 'Ride.1', side=0.80)
between('DismountHorse', 2.4, [(0, f), (0.20, d), (0.46, c), (0.78, b), (1, a)], 'Ride.1', 'Stand', side=0.80)
