"""All movements of men. A movement is a list of poses for one round, worked out from rules: a foot on the ground stays where it is while the
body goes on, knees and elbows follow, the hips rise as far as the legs allow.

MOVES: name -> list of variants; a variant is Move(poses, metres of one round, seconds of one round, loop)."""
import math
import numpy as np
from kit import V, unit, smooth, TAU
from skel import *

N = 24                                          # steps of a round
MOVES = {}
RIFLE_BUTT = V(-0.315, 0, -0.045)
LEFT_FORE = (V(0.36, 0, 0.002), V(1, 0, 0), unit(V(0, 0.15, 1)))
LEFT_AIM = (V(0.27, 0, -0.018), V(1, 0, 0), unit(V(0, 0.15, 1)))
RIGHT_GRIP = (V(0, 0, 0), unit(V(0.45, 0, 0.9)), unit(V(0, 1, 0.15)))


class Move:
    def __init__(self, poses, seconds, metres=0.0, loop=True):
        self.poses, self.seconds, self.metres, self.loop = poses, seconds, metres, loop
        self.solved = None
        self.more = {}                          # further properties: from, to, event...

    def solve(self):
        if self.solved is None:
            self.warn = []
            self.solved = [solve(p, self.warn) for p in self.poses]
        return self.solved


def move(name, seconds, metres=0.0, loop=True, n=N):
    """The function gives the pose at t in 0..1; a movement that does not repeat ends at 1."""
    def keep(f):
        poses = [f(i / n if loop else i / (n - 1)) for i in range(n)]
        MOVES.setdefault(name, []).append(Move(poses, seconds, metres, loop))
        return f
    return keep


def keyed(name, seconds, keys, loop=False, n=N, ease=True, metres=0.0):
    """keys: (time in 0..1, pose), with an optional third: 'fall' for speeding up all the way, 'line' for even speed."""
    def at(t):
        if t <= keys[0][0]:
            return keys[0][1]
        for a, b in zip(keys, keys[1:]):
            if t <= b[0]:
                k = (t - a[0]) / (b[0] - a[0])
                how = b[2] if len(b) > 2 else ''
                k = k * k if how == 'fall' else k if how == 'line' else k * k * (3 - 2 * k)
                return mix(a[1], b[1], k)
        return keys[-1][1]
    poses = [at(i / n if loop else i / (n - 1)) for i in range(n)]
    MOVES.setdefault(name, []).append(Move(poses, seconds, metres, loop))


S = lambda t: math.sin(TAU * t)
K = lambda t: math.cos(TAU * t)


# ---- Feet ----
BEND = 55.0                                     # the toes stay flat on the ground until the heel has risen so far


def rolled(pitch):
    """How far the sole under the ankle has moved ahead and up when the heel rises by so many degrees, and how far the toes are bent then: the foot
    turns about the ball while the toes stay flat, and only then tips over them."""
    if pitch <= 0:
        return 0.0, 0.0, 0.0
    bend = min(pitch, BEND)
    a, t = math.radians(pitch), math.radians(pitch - bend)
    long = TOE - BALL - 0.006
    ball = V(BALL + long * (1 - math.cos(t)), 0, long * math.sin(t))
    return ball[0] - BALL * math.cos(a), ball[2] + BALL * math.sin(a), bend


def plant(p, s, x, y, pitch=0.0, yaw=None, on='flat', z=0.0, roll=0.0):
    """Puts a foot down: `x`, `y` is where the sole under the ankle would be if the foot were flat; it is turned about the heel or the ball."""
    yaw = (10 if s == 0 else -10) if yaw is None else yaw
    q = V({'heel': HEEL, 'ball': BALL, 'flat': 0}[on], 0, 0)
    c = V(x, y, z) + rot(yaw) @ q
    p.footr[s] = V(yaw, pitch, roll)
    p.foot[s] = c - rot(yaw, pitch, roll) @ q
    if on == 'ball' and pitch > 0:
        dx, dz, p.toe[s] = rolled(pitch)
        p.foot[s] = V(x, y, z) + rot(yaw) @ V(dx, 0, 0) + V(0, 0, dz)


def step(t, metres, duty, ahead, strike=18, push=50, lift=0.05, heel=0.10, rise=0.55):
    """One foot over a round that begins as it touches the ground: (x, z, pitch) of the sole under the ankle against the body."""
    def down(t):
        x = ahead - metres * t
        k = t / duty
        if k < heel:
            pitch, q = -strike * (1 - k / heel), HEEL
        elif k < rise:
            pitch, q = 0.0, 0.0
        else:
            pitch = push * ((k - rise) / (1 - rise)) ** 1.6
            dx, dz, bend = rolled(pitch)
            return x + dx, dz, pitch, bend
        a = math.radians(pitch)
        return x + q - q * math.cos(a), q * math.sin(a), pitch, 0.0
    if t < duty:
        return down(t)
    w = (t - duty) / (1 - duty)
    (x0, z0, p0, b0), (x1, z1, p1, _b) = down(duty - 1e-9), down(0.0)
    d = 1 - duty
    v0, v1 = (x0 - down(duty - 0.01)[0]) / 0.01 * d, (down(0.01)[0] - x1) / 0.01 * d
    h = lambda a, b, va, vb, w: (2 * w**3 - 3 * w**2 + 1) * a + (w**3 - 2 * w**2 + w) * va + (3 * w**2 - 2 * w**3) * b + (w**3 - w**2) * vb
    z = z0 + (z1 - z0) * float(smooth(0, 1, w)) + lift * math.sin(math.pi * min(1, w * 1.15)) ** 1.0 * (1 - 0.35 * w)
    pitch = p0 * (1 - float(smooth(0.05, 0.75, w))) + p1 * float(smooth(0.25, 1.0, w)) + 12 * math.sin(math.pi * w) * (1 - w)
    toe = (TOE - 0.02) * math.sin(math.radians(max(0.0, pitch)))        # the toes clear the ground by two fingers
    return h(x0, x1, v0, v1, w), max(z, toe + 0.018 * math.sin(math.pi * w)), pitch, b0 * (1 - float(smooth(0.0, 0.35, w)))


def gait(poses, metres, duty, ahead, apart=0.085, crouch=0.0, slack=0.996, yaws=6, chest=6, sway=0.016, tip=2.5, lean=4, hop=None, **foot):
    """Legs, hips and trunk of a walk or run. The hips go as high as the legs that carry allow, evened out."""
    n = len(poses)
    top = np.full(n, 9.0)
    for i, p in enumerate(poses):
        t = i / n
        for s in (0, 1):
            u = (t + 0.5 * s) % 1
            x, z, pitch, p.toe[s] = step(u, metres, duty, ahead, **foot)
            y = (1 - 2 * s) * apart
            p.foot[s], p.footr[s] = V(x, y, z), V((1 - 2 * s) * 7, pitch, 0)
            p.knee[s] = V(1, 0.10 * (1 - 2 * s), 0)
        p.hipr = rot(-yaws * K(t), lean * 0.4, tip * S(t - 0.04))
        p.hips = V(0, sway * S(t - 0.02), 0.975)
        p.spine = V((yaws + chest) * K(t), lean * 0.6, -tip * 1.2 * S(t - 0.04))
        p.head = V(0, 2, 0)
        for s in (0, 1):
            u = (t + 0.5 * s) % 1
            if u < duty or hop is None:
                hip = p.hips + p.hipr @ (JOINT[THIGH + LEG[s]] - JOINT[HIPS])
                ankle = p.foot[s] - rot(*p.footr[s]) @ SOLE
                r = (THIGH_L + SHIN_L) * slack
                top[i] = min(top[i], ankle[2] + math.sqrt(max(0.05, r * r - (ankle[0] - hip[0]) ** 2 - (ankle[1] - hip[1]) ** 2)) - hip[2] + 0.975)
    if hop is None:
        f = np.fft.rfft(top)
        f[3:] = 0
        z = np.fft.irfft(f, n)
        z -= max(0, (z - top).max() - 0.004)
        for p, q in zip(poses, z):
            p.hips[2] = q - crouch
    else:                                       # a run: lowest while a foot carries, highest in the air
        z = float(np.min(top)) + hop * (0.5 - 0.5 * np.cos(2 * TAU * (np.arange(n) / n - duty / 2)))
        z -= max(0, (z - top).max() - 0.004)
        for p, q in zip(poses, z):
            p.hips[2] = q - crouch
        for i, p in enumerate(poses):           # a foot in the air comes no farther than the leg allows
            for s in (0, 1):
                hip = p.hips + p.hipr @ (JOINT[THIGH + LEG[s]] - JOINT[HIPS])
                ankle = p.foot[s] - rot(*p.footr[s]) @ SOLE
                over = np.linalg.norm(ankle - hip) - (THIGH_L + SHIN_L) * 0.997
                if (i / n + 0.5 * s) % 1 >= duty and over > 0:
                    p.foot[s] = p.foot[s] + unit(hip - ankle) * over
    return poses


# ---- Hands and weapons ----
def chest_point(p, v):
    r, at = solve(p)
    return at[CHEST] + r[CHEST] @ (np.asarray(v, float) - JOINT[CHEST]), r[CHEST]


def swing(p, s, angle, bend=20, out=9, thumb=None):
    """Lets an arm hang from the shoulder, swung forward by so many degrees and bent at the elbow."""
    o, _ = chest_point(p, SHOULDER * V(1, 1 - 2 * s, 1))
    g = 1 - 2 * s
    d = lambda a: unit(V(math.sin(math.radians(a)), g * math.sin(math.radians(out)), -math.cos(math.radians(a))))
    w = o + d(angle) * UPPER_L * 0.995 + d(angle + bend) * FORE_L * 0.995
    p.hand[s] = (w, None, V(1, -0.35 * g, 0) if thumb is None else thumb)
    p.elbow[s] = V(-1, 0.25 * g, -0.2)
    p.hold[s] = None


def hold(p, pos, yaw, pitch, roll=0, left=LEFT_FORE, right=RIGHT_GRIP):
    p.weapon, p.weaponr, p.weapon_on = np.asarray(pos, float), about(yaw, pitch, roll), -1
    p.hold = [left, right]


def shoulder(p, yaw=0.0, pitch=0.0, roll=0.0, at=V(0.085, 0.045, 0.012), left=LEFT_AIM, right=RIGHT_GRIP, butt=RIFLE_BUTT):
    """The butt in the right shoulder, the muzzle that way."""
    p.weaponr, p.weapon_on = about(yaw, pitch, roll), -1
    c, r = chest_point(p, SHOULDER * V(1, -1, 1) + at)
    p.weapon = c - p.weaponr @ butt
    p.hold = [left, right]


def sling(p, way=0):
    """The rifle on its strap over the right shoulder, muzzle up; or (1) across the back."""
    p.weapon_on = CHEST
    if way == 0:
        x = unit(V(0.10, 0.10, 1))
        p.weaponr = frame(x, V(1, -0.25, 0))
        p.weapon = V(-0.205, -0.225, 1.03)
        p.strap = (V(0.128, -0.168, 1.235), V(0.122, -0.148, 1.395), V(-0.012, -0.136, 1.494))       # from the butt round the front of the shoulder and over it
    else:
        x = unit(V(-0.02, 0.62, 0.80))
        p.weaponr = frame(x, V(1, 0, 0))
        p.weapon = V(-0.27, -0.12, 1.15)
        p.strap = (V(0.170, -0.080, 1.160), V(0.160, 0.066, 1.385), V(0.030, 0.112, 1.506))         # under the right arm, across the breast, over the left shoulder


def on_strap(p):
    """The right hand holds the strap before the chest."""
    c, r = chest_point(p, V(0.125, -0.165, 1.27))
    p.hold[1] = None
    p.hand[1] = (c, unit(r @ V(-0.15, 0.45, 0.9)), r @ V(0.3, -0.8, 0.5))
    p.elbow[1] = V(-0.5, -0.8, -1)


# ---- Standing ----
def stand(weight=0.3, turn=0.0):
    """At ease with the weight on one leg."""
    p = Pose()
    plant(p, 0, 0.075, 0.125, yaw=20), plant(p, 1, -0.045, -0.105, yaw=-14)
    p.hips = V(-0.010, -0.078 * weight, 0.955 - 0.006 * abs(weight))
    p.hipr = rot(turn, 1, 5.5 * weight)         # the hip over the leg that carries stands higher, the shoulders lean the other way
    p.spine = V(0, 3, -8.0 * weight)
    p.knee = [V(1, 0.25, 0), V(1, -0.25, 0)]
    return p


@move('Stand', 7.0)
def _(t):                                       # rifle before the body
    p = stand(0.75 + 0.20 * S(t))
    p.spine += V(4 * S(t), 0.8 * S(2 * t), 0)
    p.head = V(22 * S(t) + 8 * S(2 * t), 5, -2)
    c, _r = chest_point(p, V(0.185, -0.105, 1.060))
    hold(p, c, 55, 30, 12)
    p.elbow = [V(-0.7, 0.45, -1), V(-1, -0.35, -0.7)]
    return p


@move('Stand', 9.0)
def _(t):                                       # rifle slung, a hand on the strap
    p = stand(-0.5 + 0.35 * S(t))
    p.spine += V(3 * S(t), 0.8 * S(3 * t), 0)
    p.head = V(-15 + 28 * S(t), 4 + 3 * S(2 * t), 0)
    sling(p)
    on_strap(p)
    swing(p, 0, 4 + 2 * S(t), 14)
    return p


@move('Stand', 8.0)
def _(t):                                       # butt on the ground, both hands near the muzzle
    p = stand(0.5 + 0.2 * S(t))
    p.spine += V(2 * S(t), 3 + 0.8 * S(2 * t), 0)
    p.head = V(12 + 20 * S(t + 0.2), 6, 0)
    p.weapon, p.weaponr = V(0.235, -0.13, 0.322), frame(unit(V(-0.10, 0.16, 1)), V(0, 1, 0))
    p.hold[1] = (V(0.62, 0, 0.02), V(1, 0, 0), unit(V(0, 0.75, 0.66)))
    swing(p, 0, 6 + 2 * S(t), 16)
    p.elbow[1] = V(-0.6, -0.7, -0.5)
    return p


# ---- On the march ----  114 steps a minute of 80 cm was the drill book's marching pace; the game's round is 1.55 m, two easy steps
def marching(metres=1.55, **more):
    q = dict(duty=0.60, ahead=0.375, lean=5, strike=20, push=52, lift=0.045)
    q.update(more)
    return gait([Pose() for _ in range(N)], metres, **q)


def arms(poses, sides, swing_=22, bias=2, bend=18):
    for i, p in enumerate(poses):
        t = i / len(poses)
        for s in sides:
            a = swing_ * K(t + 0.5 + 0.5 * s - 0.02)
            swing(p, s, bias + a, bend + 0.5 * max(0, a))


def add(name, poses, seconds, metres):
    MOVES.setdefault(name, []).append(Move(poses, seconds, metres, True))


a = marching()
for i, p in enumerate(a):
    sling(p), on_strap(p)
arms(a, (0,))
add('March', a, 1.10, 1.55)

a = marching(lean=7, chest=8, sway=0.020)
for i, p in enumerate(a):                       # a tired man: head down, both arms loose
    sling(p, 1)
    p.head = V(4 * S(i / N), 12, 2 * S(i / N))
arms(a, (0, 1), 17, 5, 24)
add('March', a, 1.10, 1.55)

a = marching(lean=5, tip=3.2)
for i, p in enumerate(a):                       # rifle on the left shoulder, the butt in the hand
    t = i / N
    c, r = chest_point(p, V(0.10, 0.150, 1.215))
    p.weaponr = r @ frame(unit(V(-0.62, 0.06, 0.78)), V(0, -1, 0.0))
    p.weapon = c
    p.hold[0] = (V(-0.285, 0, -0.050), unit(V(0.55, 0, 0.9)), V(0, -1, 0))
    p.elbow[0] = V(-0.7, 0.6, -1)
    p.head = V(-6 + 6 * S(t), 3, 0)
arms(a, (1,), 23)
add('March', a, 1.10, 1.55)


# ---- Towards the enemy ----
def advancing(**more):
    q = dict(duty=0.62, ahead=0.40, lean=17, crouch=0.045, strike=12, push=46, lift=0.06, yaws=5, chest=4, apart=0.095)
    q.update(more)
    return gait([Pose() for _ in range(N)], 1.55, **q)


a = advancing()
for i, p in enumerate(a):
    t = i / N
    p.head = V(8 * S(t), 4, 0)
    c, r = chest_point(p, V(0.225, -0.120, 1.09))
    hold(p, c + V(0, 0, 0.008 * K(2 * t)), 26 + 2 * S(t), 4, 6)
    p.elbow = [V(-0.4, 0.7, -0.9), V(-1, -0.6, -0.3)]
add('Advance', a, 1.05, 1.55)
a = advancing(lean=22, crouch=0.07)
for i, p in enumerate(a):
    t = i / N
    p.head = V(-6 * S(t), 3, 0)
    c, r = chest_point(p, V(0.225, -0.10, 1.08))
    hold(p, c + V(0, 0, 0.008 * K(2 * t)), 62 + 2 * S(t), 30, 12)
    p.elbow = [V(-0.4, 0.8, -0.8), V(-1, -0.6, -0.3)]
add('Advance', a, 1.05, 1.55)
a = advancing(lean=14, crouch=0.03, sway=0.022)
for i, p in enumerate(a):                       # looks to the left, the muzzle low before him
    t = i / N
    p.head = V(24 + 10 * S(t), 5, -2)
    c, r = chest_point(p, V(0.215, -0.135, 1.07))
    hold(p, c + V(0, 0, 0.010 * K(2 * t)), 18 + 3 * S(t), -14, 4)
    p.elbow = [V(-0.5, 0.5, -1), V(-1, -0.4, -0.5)]
add('Advance', a, 1.05, 1.55)
a = advancing(lean=20, crouch=0.06, sway=0.014, yaws=7)
for i, p in enumerate(a):                       # the rifle carried in the right hand at the balance, the left arm out for the furrows
    t = i / N
    p.head = V(-14 + 8 * S(t), 6, 0)
    swing(p, 1, 6 + 8 * K(t - 0.02), 14, 12)
    w, _f, th = p.hand[1]
    p.weaponr, p.weapon_on = about(3 * S(t), 2 - 5 * K(t)), -1
    o = V(0.17, 0, 0.0)
    p.hold[1] = (o, V(1, 0, 0), V(0, 1, 0))
    p.weapon = w + V(0, CURL, -GRIP) - p.weaponr @ o
arms(a, (0,), 20, 8, 34)
add('Advance', a, 1.05, 1.55)


def running(metres=2.3, **more):
    q = dict(duty=0.36, ahead=0.30, lean=24, strike=4, push=62, lift=0.20, yaws=9, chest=9, sway=0.012, tip=3, hop=0.055, crouch=0.015, apart=0.07, heel=0.12, rise=0.42)
    q.update(more)
    return gait([Pose() for _ in range(N)], metres, **q)


a = running()
for i, p in enumerate(a):                       # rifle in both hands
    t = i / N
    p.head = V(4 * S(t), 2, 0)
    c, r = chest_point(p, V(0.225, -0.10, 1.13))
    hold(p, c, 58 + 7 * S(t), 26, 10)
    p.elbow = [V(-0.5, 0.8, -0.7), V(-1, -0.7, -0.2)]
add('Run', a, 0.78, 2.3)
a = running(lean=30, crouch=0.04)
for i, p in enumerate(a):                       # rifle in the right hand at the balance, the left arm swings
    t = i / N
    p.head = V(-5 * S(t), 0, 0)
    swing(p, 1, 14 + 26 * K(t - 0.02), 28, 14)
    w, _f, th = p.hand[1]
    p.weaponr, p.weapon_on = about(4 * S(t), 4 - 12 * K(t)), -1
    o = V(0.17, 0, 0.0)
    p.hold[1] = (o, V(1, 0, 0), V(0, 1, 0))
    p.weapon = w + V(0, CURL, -GRIP) - p.weaponr @ o
arms(a, (0,), 34, -4, 58)
add('Run', a, 0.78, 2.3)


# ---- Down on a knee ----
def kneeling(lean=10, low=0.0):
    p = Pose()
    p.hips, p.hipr = V(-0.13, -0.02, 0.405 - low), rot(-38, lean * 0.3, 0)
    p.spine = V(8, lean, 3)
    plant(p, 0, 0.36, 0.12, yaw=-8)
    plant(p, 1, -0.31, -0.215, pitch=72, yaw=-14, on='ball')
    p.knee = [V(0.5, 0.05, 1), V(1, -0.35, -0.75)]
    return p


@move('Kneel', 6.0)
def _(t):                                       # at the shoulder, the left elbow on the knee
    p = kneeling(16)
    p.spine += V(0, 0.8 * S(t), 0)
    shoulder(p, 2.5 * S(t), 0.6 * S(2 * t))
    p.head = V(-8, 10, 14)
    p.elbow = [V(0.1, 0.25, -1), V(-0.3, -1, -0.45)]
    return p


@move('Kneel', 7.0)
def _(t):                                       # rifle lowered, looking about
    p = kneeling(12)
    p.head = V(26 * S(t), 4, 0)
    c, r = chest_point(p, V(0.24, -0.08, 1.12))
    hold(p, c, 18 + 5 * S(t), 14, 6)
    p.elbow = [V(0.1, 0.5, -1), V(-0.4, -1, -0.5)]
    return p


# ---- On the ground ----
def lay_leg(p, s, way, bend=0.0, toes=None, sole=None, z=0.055, knee=None):
    """A leg lying on the ground: from the hip that way, drawn up by `bend` (0 to 1); the foot by where its toes and its sole point."""
    hip = p.hips + p.hipr @ (JOINT[THIGH + LEG[s]] - JOINT[HIPS])
    way = unit(V(way[0], way[1], 0))
    l = (THIGH_L + SHIN_L) * (0.992 - bend)
    a = hip + way * math.sqrt(max(0.01, l * l - (hip[2] - z) ** 2))
    a[2] = z
    t = V(0, 1 - 2 * s, -0.15) if toes is None else np.asarray(toes, float)
    up = unit(way * -1 if sole is None else -np.asarray(sole, float))
    t = unit(t - up * (t @ up))
    p.footm[s] = np.stack([t, np.cross(up, t), up], 1)
    p.foot[s] = a + p.footm[s] @ SOLE
    p.knee[s] = V(0, (1 - 2 * s), 0.05) if knee is None else np.asarray(knee, float)


def lying(turn=12, up=20, spread=1.0):
    """On the belly behind the rifle, propped on the elbows; the legs lie off to the left."""
    p = Pose()
    p.heading = -turn
    f = rot(-turn)
    p.hips, p.hipr = f @ V(-0.62, 0, 0.125), f @ rot(0, 84)
    p.spine = V(0, -up, 0)
    for s, y in ((0, 0.24), (1, -0.22)):
        g = 1 - 2 * s
        lay_leg(p, s, f @ V(-1, y * spread, 0), toes=f @ V(-0.35, g, -0.12))
    p.elbow = [V(0.2, 0.35, -1), V(0.0, -0.55, -1)]
    return p


def prone_aim(p, yaw=0.0, pitch=0.0, **more):
    p.bipod = 1.0
    shoulder(p, yaw, pitch, at=V(0.095, 0.05, 0.035), left=(V(0.235, 0, -0.022), V(1, 0, 0), unit(V(0, 0.15, 1))), **more)


@move('Prone', 6.0)
def _(t):
    p = lying(14, 24)
    p.hips[2] += 0.004 * S(t)
    prone_aim(p, 2.0 * S(t), 0.5 * S(2 * t))
    p.headr = rot(-4, 8, 12)
    return p


@move('Prone', 7.0)
def _(t):                                       # one knee drawn up, head raised
    p = lying(24, 28)
    f = rot(-24)
    lay_leg(p, 1, f @ V(-0.8, -0.75, 0), 0.24, toes=f @ V(-0.5, -1, -0.1), knee=f @ V(0.6, -1, 0))
    prone_aim(p, 4 + 2 * S(t), -1.5)
    p.headr = rot(14 * S(t), -2, 4)
    return p


@move('Prone', 6.5)
def _(t):                                       # nearly straight behind the rifle, legs wide
    p = lying(9, 22, 1.9)
    prone_aim(p, 2 + 2.5 * S(t), 0.4 * S(2 * t))
    p.headr = rot(-8, 8, 11)
    return p


@move('Prone', 7.5)
def _(t):                                       # well to the side, the legs together, one foot crossed over the other
    p = lying(36, 25, 0.35)
    prone_aim(p, 7 + 3 * S(t), 0.8)
    p.headr = rot(3 + 3 * S(t), 7, 11)
    return p


@move('Hug', 5.0)
def _(t):                                       # flat, face down, a hand on the helmet
    p = lying(8, -2, 0.8)
    p.hips[2] = 0.115
    p.hipr = rot(-8, 88.5 + 0.6 * S(t))
    p.headr = rot(35, 82, 0)
    p.hand[0] = (V(0.10, 0.10, 0.30), V(0.35, -0.75, 0.15), V(0.8, 0.5, 0))
    p.elbow[0] = V(0.3, 1, -0.2)
    p.weapon, p.weaponr = V(-0.02, -0.40, 0.055), about(6, 0, 88)
    p.hand[1] = (V(0.02, -0.33, 0.085), V(0.9, -0.35, -0.1), V(-0.1, 1, 0))
    p.elbow[1] = V(-0.2, -1, 0.1)
    return p


@move('Hug', 4.0)
def _(t):                                       # pressed against the ground, both arms about the rifle
    p = lying(-6, -1, 1.1)
    p.hips[2] = 0.115
    p.hipr = rot(6, 88 + 0.8 * S(t))
    p.headr = rot(-30, 80, 0)
    p.weapon, p.weaponr = V(-0.12, 0.30, 0.055), about(-25, 0, 85)
    p.hand[0] = (V(0.03, 0.26, 0.085), V(0.8, -0.4, -0.1), V(0, -1, 0))
    p.hand[1] = (V(0.08, -0.20, 0.085), V(0.8, 0.5, -0.1), V(0, 1, 0))
    p.elbow = [V(0, 1, 0.1), V(0, -1, 0.1)]
    lay_leg(p, 0, V(-0.8, 0.8, 0), 0.22, toes=V(-0.4, 1, -0.1), knee=V(0.6, 1, 0))
    return p


# ---- At rest ----
@move('SitDown', 8.0)
def _(t):                                       # knees up, rifle against the shoulder
    p = Pose()
    p.hips, p.hipr = V(-0.10, 0, 0.115), rot(0, -14)
    p.spine = V(3 * S(t), 34 + 1.2 * S(2 * t), 0)
    plant(p, 0, 0.42, 0.15, yaw=12), plant(p, 1, 0.36, -0.17, yaw=-14)
    p.knee = [V(0.2, 0.15, 1), V(0.2, -0.15, 1)]
    p.head = V(18 * S(t), 10, 0)
    p.weapon, p.weaponr = V(0.14, -0.05, 0.335), frame(unit(V(-0.12, -0.24, 1)), V(0, 1, 0))
    p.hold[1] = (V(0.33, 0, 0.01), V(1, 0, 0), unit(V(-0.2, 1, 0.2)))
    p.hand[0] = (V(0.20, 0.16, 0.50), V(0.8, -0.5, -0.35), V(0.5, 0, 0.8))
    p.elbow = [V(-0.3, 1, -0.4), V(-0.4, -1, -0.5)]
    return p


@move('SitDown', 9.0)
def _(t):                                       # legs stretched out, leaning back on a hand
    p = Pose()
    p.hips, p.hipr = V(-0.10, 0, 0.115), rot(0, -28)
    p.spine = V(-6, 14 + 1.0 * S(2 * t), 4)
    plant(p, 0, 0.71, 0.13, pitch=-52, yaw=20, on='heel'), plant(p, 1, 0.46, -0.16, yaw=-10)
    p.knee = [V(0.1, 0.2, 1), V(0.2, -0.15, 1)]
    p.head = V(-14 + 22 * S(t), 2, 0)
    p.hand[0] = (V(-0.42, 0.30, 0.085), V(-0.4, 0.5, -0.75), V(0.6, 0.6, 0.2))
    p.hand[1] = (V(0.18, -0.17, 0.50), V(0.9, 0.2, -0.45), V(0.2, 0.9, 0.4))
    p.elbow = [V(-0.8, 0.5, 0.2), V(-0.4, -1, -0.5)]
    p.weapon, p.weaponr = V(-0.05, -0.42, 0.05), about(8, 0, 88)
    return p


@move('SitDown', 8.0)
def _(t):                                       # legs crossed, bent over something in his hands
    p = Pose()
    p.hips, p.hipr = V(-0.08, 0, 0.115), rot(0, 4)
    p.spine = V(0, 26 + 1.2 * S(2 * t), 0)
    p.foot, p.footr = [V(0.17, -0.10, 0.045), V(0.30, 0.12, 0.045)], [V(-70, 0, -60), V(70, 0, 60)]
    p.knee = [V(0.3, 1, 0.15), V(0.3, -1, 0.15)]
    p.head = V(6 * S(t), 34 - 22 * float(smooth(0.6, 0.7, t) * smooth(0.95, 0.85, t)), 0)
    p.hand[0] = (V(0.24, 0.10, 0.36), V(0.6, -0.7, 0.1), V(0.4, 0.3, 0.8))
    p.hand[1] = (V(0.24, -0.10, 0.37 + 0.10 * max(0, S(t * 2))), V(0.6, 0.7, 0.1), V(0.4, -0.3, 0.8))
    p.elbow = [V(-0.2, 1, -0.6), V(-0.2, -1, -0.6)]
    p.weapon, p.weaponr = V(0.02, 0.42, 0.05), about(-4, 0, -88)
    return p


# ---- Halts ----  LieDown, Eat, Talk, Sentry, Warm, Sleep, Groom, LeadHorse: villages and road halts, where the rifles are stacked
def lie_frame(head, face):
    """The turn of a body whose head points that way and whose front faces that way."""
    z = unit(head)
    x = unit(np.asarray(face, float) - z * (np.asarray(face, float) @ z))
    return np.stack([x, np.cross(z, x), z], 1)


def aside(p, x=0.0, y=-0.45, yaw=6):
    """The rifle laid on the ground beside him."""
    p.weapon, p.weaponr = V(x, y, 0.05), about(yaw, 0, 88)


@move('LieDown', 9.0)
def _(t):                                       # on his back, hands under the head, one knee up
    p = Pose()
    b = 0.004 * S(2 * t)
    p.hips, p.hipr, p.spine = V(-0.35, 0, 0.115), rot(0, -88), V(0, 5 + 30 * b, 0)
    p.headr = rot(0, -62) @ rot(12 * S(t))
    plant(p, 0, 0.16, 0.12, yaw=8)
    p.knee[0] = V(0.1, 0.15, 1)
    lay_leg(p, 1, V(1, -0.18, 0), 0.02, toes=V(0.35, -0.75, 0.6), sole=V(1, -0.1, -0.2), knee=V(0, -0.5, 1))
    for s in (0, 1):
        g = 1 - 2 * s
        p.hand[s] = (V(-1.10, 0.155 * g, 0.10), V(0.2, -0.95 * g, 0.1), V(-0.4, 0, 0.9))
        p.elbow[s] = V(-0.5, 1.0 * g, -0.1)
    aside(p, -0.4, -0.75)
    return p


@move('LieDown', 10.0)
def _(t):                                       # asleep on his side, the head on an arm
    p = Pose()
    b = 0.010 * S(2 * t)
    p.hips, p.hipr, p.spine = V(-0.20, 0.0, 0.165), lie_frame(V(-1, 0.10, 0.02), V(0.10, 1, -0.10)), V(0, 24 + 60 * b, 0)
    p.headr = lie_frame(V(-1, 0.42, 0.16), V(0.45, 1, -0.05))
    lay_leg(p, 0, V(0.62, 0.80, 0), 0.32, toes=V(0.3, 1, -0.1), sole=V(1, -0.3, -0.1), z=0.10, knee=V(-0.3, 1, 0.15))
    lay_leg(p, 1, V(0.80, 0.42, 0), 0.20, toes=V(0.3, 1, -0.1), sole=V(1, -0.3, -0.1), z=0.05, knee=V(-0.3, 1, 0.0))
    p.hand = [(V(-0.62, 0.52, 0.06), V(0.2, 1, -0.05), V(-1, 0.2, 0.1)), (V(-0.95, 0.42, 0.055), V(-1, 0.3, 0), V(0, 0.5, 1))]
    p.elbow = [V(0.6, 0.2, 0.5), V(0.4, 1, 0)]
    aside(p, -0.4, 1.05, 178)
    return p


@move('LieDown', 8.0)
def _(t):                                       # on the belly, chin on his arms, a foot in the air
    p = lying(0, 14, 1.0)
    p.headr = rot(16 * S(t), 14, 0)
    k = 0.06 * S(3 * t)
    hip = p.hips + p.hipr @ (JOINT[THIGH] - JOINT[HIPS])
    p.foot[0], p.footr[0], p.footm[0] = hip + V(-0.42 + k, 0.10, 0.44), V(0, 170, 0), None
    p.knee[0] = V(0.0, 0.2, -1)
    for s in (0, 1):
        g = 1 - 2 * s
        p.hand[s] = (V(0.20, 0.17 * g, 0.075), V(0.3, -0.95 * g, 0), V(0.9, 0.3 * g, 0.3))
        p.elbow[s] = V(0.3, 1.0 * g, -0.5)
    aside(p, -0.2, 0.62, 2)
    return p


def spoon(t):
    """0 in the tin, 1 at the mouth."""
    return float(smooth(0.10, 0.30, t) * smooth(0.58, 0.42, t))


def tin_and_spoon(p, tin, mouth, t):
    """The mess tin (in `prop`) in the left hand, a spoon in the right."""
    k = spoon(t)
    p.prop, p.propr = tin, np.eye(3)
    p.hand[0] = (tin + V(-0.03, 0.10, -0.045), V(0.45, -0.85, 0.05), V(0.2, 0.3, 0.9))
    c = tin + V(-0.02, -0.02, 0.105)
    p.hand[1] = (c * (1 - k) + (mouth + V(0.02, -0.105, -0.075)) * k, unit(V(0.45, 0.6, -0.5) * (1 - k) + V(-0.35, 0.75, 0.55) * k), V(0.2, 0.4, 0.9))
    p.elbow = [V(-0.3, 0.8, -0.9), V(-0.4, -1, -0.6)]


@move('Eat', 3.6)
def _(t):                                       # sitting on the ground, legs crossed
    p = Pose()
    p.hips, p.hipr, p.spine = V(-0.08, 0, 0.115), rot(0, 2), V(0, 24, 0)
    p.foot, p.footr = [V(0.17, -0.10, 0.045), V(0.30, 0.12, 0.045)], [V(-70, 0, -60), V(70, 0, 60)]
    p.knee = [V(0.3, 1, 0.15), V(0.3, -1, 0.15)]
    p.head = V(0, 24 - 10 * spoon(t), 0)
    c, r = chest_point(p, V(0.10, 0, 1.585))
    tin_and_spoon(p, V(0.27, 0.05, 0.36), c, t)
    aside(p, 0.0, 0.62, -4)
    return p


@move('Eat', 4.2)
def _(t):                                       # standing
    p = stand(0.35 + 0.1 * S(t))
    p.spine += V(0, 8, 0)
    p.head = V(6 * S(t), 18 - 10 * spoon(t), 0)
    c, r = chest_point(p, V(0.09, 0, 1.585))
    tin_and_spoon(p, V(0.29, 0.04, 1.12), c, t)
    sling(p, 1)
    return p


@move('Eat', 7.0)
def _(t):                                       # sitting, drinks from the bottle, then rests it on the knee
    p = Pose()
    k = float(smooth(0.15, 0.27, t) * smooth(0.62, 0.50, t))
    p.hips, p.hipr, p.spine = V(-0.10, 0, 0.115), rot(0, -14), V(0, 30 - 22 * k, 0)
    plant(p, 0, 0.42, 0.15, yaw=12), plant(p, 1, 0.30, -0.17, yaw=-14)
    p.knee = [V(0.2, 0.15, 1), V(0.2, -0.15, 1)]
    p.head = V(10 * S(t) * (1 - k), 8 - 34 * k, 0)
    c, r = chest_point(p, V(0.115, -0.03, 1.575))
    m = c + V(0.05, -0.02, 0.02)
    l = V(0.24, -0.16, 0.52)
    w = l * (1 - k) + m * k
    p.hand[1] = (w + V(0, -0.075, 0.0), V(0.4, 0.8, 0.2 + 0.3 * k), V(0.2, -0.2, 0.9))
    p.prop, p.propr = w + V(0.05, 0.02, 0.0), rot(0, -100 * k)
    p.hand[0] = (V(0.20, 0.16, 0.50), V(0.8, -0.5, -0.35), V(0.5, 0, 0.8))
    p.elbow = [V(-0.3, 1, -0.4), V(-0.4, -1, -0.5)]
    aside(p, -0.1, -0.5)
    return p


@move('Talk', 6.0)
def _(t):                                       # speaks with his hands
    p = stand(0.3 + 0.2 * S(t))
    p.spine += V(4 * S(t), 2, 0)
    p.head = V(12 * S(t), 3 + 3 * S(3 * t), 3 * S(2 * t))
    k = float(smooth(0.05, 0.15, t) * smooth(0.60, 0.48, t))
    a = V(0.31, 0.17, 1.17 + 0.05 * S(5 * t)) * k + V(0.05, 0.27, 0.86) * (1 - k)
    p.hand[0] = (a, V(0.85, -0.1, 0.25) * k + V(0.1, 0.0, -1) * (1 - k), V(0.0, 0.3, 1) * k + V(1, -0.3, 0) * (1 - k))
    p.hand[1] = (V(0.135, -0.155, 1.00), V(0.45, 0.8, -0.35), V(0.3, 0.2, 0.9))
    p.elbow = [V(-0.7, 0.6, -1), V(-0.5, -1, -0.2)]
    sling(p, 1)
    return p


@move('Talk', 7.5)
def _(t):                                       # listens, thumbs in the belt, nods
    p = stand(-0.6 + 0.15 * S(t))
    p.spine += V(-3 + 2 * S(t), -1, 0)
    p.head = V(-8 + 8 * S(t), 4 + 5 * max(0, S(2 * t)) * abs(S(6 * t)), -3)
    for s in (0, 1):
        g = 1 - 2 * s
        p.hand[s] = (V(0.125, 0.195 * g, 1.045), V(0.35, -0.55 * g, -0.75), V(-0.1, -0.7 * g, 0.7))
        p.elbow[s] = V(-0.35, 1 * g, 0.0)
    sling(p, 1)
    return p


@move('Talk', 8.0)
def _(t):                                       # smokes
    p = stand(0.6 + 0.1 * S(t))
    p.spine += V(3 * S(t), 0, 0)
    k = float(smooth(0.10, 0.20, t) * smooth(0.42, 0.32, t))
    p.head = V(14 * S(t + 0.3) * (1 - k), 2 - 8 * float(smooth(0.42, 0.50, t) * smooth(0.70, 0.60, t)), 0)
    c, r = chest_point(p, V(0.115, 0, 1.585))
    a, b = c + V(0.055, -0.095, -0.02), V(0.21, -0.22, 1.05)
    p.hand[1] = (a * k + b * (1 - k), unit(V(-0.25, 0.75, 0.6) * k + V(0.85, 0.2, 0.2) * (1 - k)), V(0.2, 0.3, 0.9))
    p.elbow[1] = V(-0.5, -0.8, -0.7)
    p.hand[0] = (V(-0.10, 0.17, 1.0), V(-0.55, -0.6, -0.5), V(-0.2, 0.2, 0.9))
    p.elbow[0] = V(-0.6, 1, -0.1)
    sling(p, 1)
    return p


@move('Sentry', 12.0)
def _(t):                                       # upright, rifle slung, turns to look one way, then the other
    p = Pose()
    y = 24 * float(smooth(0.05, 0.20, t) * smooth(0.50, 0.40, t) - smooth(0.55, 0.70, t) * smooth(1.0, 0.90, t))
    plant(p, 0, 0.0, 0.115, yaw=14), plant(p, 1, 0.0, -0.115, yaw=-14)
    p.hips, p.hipr = V(-0.005, 0.01 * S(t), 0.968), rot(y * 0.25)
    p.spine = V(y * 0.5, -2 + 0.6 * S(4 * t), 0)
    p.head = V(y * 1.9, 0, 0)
    sling(p)
    on_strap(p)
    swing(p, 0, 2, 10)
    return p


@move('Warm', 6.0)
def _(t):                                       # squats before a fire or a kitchen, hands held out
    p = Pose()
    p.hips, p.hipr, p.spine = V(-0.24, 0, 0.30), rot(0, 14), V(2 * S(t), 24 + S(2 * t), 0)
    plant(p, 0, 0.02, 0.15, pitch=16, yaw=16, on='ball'), plant(p, 1, 0.06, -0.15, pitch=6, yaw=-16, on='ball')
    p.knee = [V(1, 0.35, 0.8), V(1, -0.35, 0.8)]
    p.head = V(10 * S(t), 12, 0)
    r = 0.02 * S(5 * t)
    p.hand = [(V(0.33, 0.12 + r, 0.62), V(0.95, -0.15, 0.25), V(0.1, -0.9, 0.3)), (V(0.33, -0.12 - r, 0.62), V(0.95, 0.15, 0.25), V(0.1, 0.9, 0.3))]
    p.elbow = [V(-0.2, 0.8, -1), V(-0.2, -0.8, -1)]
    sling(p, 1)
    return p


@move('Sleep', 9.0)
def _(t):                                       # sitting, the head on arms and knees
    p = Pose()
    p.hips, p.hipr, p.spine = V(-0.10, 0, 0.115), rot(0, 6), V(0, 36 + 1.5 * S(2 * t), 0)
    plant(p, 0, 0.30, 0.13, yaw=8), plant(p, 1, 0.26, -0.13, yaw=-8)
    p.knee = [V(0.2, 0.05, 1), V(0.2, -0.05, 1)]
    p.head = V(14, 62 + 2 * S(2 * t), 0)
    p.hand = [(V(0.28, -0.05, 0.545), V(0.2, -1, -0.1), V(0.9, 0.2, 0.3)), (V(0.24, 0.07, 0.575), V(0.2, 1, -0.1), V(0.9, -0.2, 0.3))]
    p.elbow = [V(0.1, 1, 0), V(0.1, -1, 0)]
    aside(p, -0.1, -0.5)
    return p


@move('Groom', 2.4)
def _(t):                                       # rubs down a horse that stands before him, its flank at 0.55 m
    p = Pose()
    plant(p, 0, 0.10, 0.13), plant(p, 1, -0.10, -0.13)
    k = S(t)
    p.hips, p.hipr, p.spine = V(0.0, 0.01 * k, 0.94), rot(-3 * k, 6), V(-6 * k, 12, 0)
    p.head = V(0, 14, 0)
    p.hand[1] = (V(0.44, -0.12 + 0.13 * K(t), 1.20 + 0.16 * k), V(0.5, 0.1, 0.85), V(0.1, 0.95, -0.2))
    p.hand[0] = (V(0.42, 0.24, 1.34), V(0.5, -0.2, 0.85), V(0.1, -0.95, -0.2))
    p.elbow = [V(-0.3, 1, -0.7), V(-0.4, -1, -0.6)]
    sling(p, 1)
    return p


# ---- Hands up ----
@move('HandsUp', 6.0)
def _(t):
    p = stand(0.2 + 0.2 * S(t))
    p.head = V(10 * S(t), 8, 0)
    p.spine += V(0, -3, 0)
    b = 0.012 * S(2 * t)
    p.hand = [(V(0.06, 0.30, 1.80 + b), V(0.05, -0.1, 1), V(0.2, -1, 0)), (V(0.05, -0.31, 1.78 - b), V(0.05, 0.1, 1), V(0.2, 1, 0))]
    p.elbow = [V(0.1, 1, -0.4), V(0.1, -1, -0.4)]
    p.weapon = V(0, 0, -3)
    return p


a = marching(lean=6, chest=4)
for i, p in enumerate(a):                       # marched off, hands behind the head
    t = i / N
    p.head = V(0, 16, 0)
    for s in (0, 1):
        g = 1 - 2 * s
        c, r = chest_point(p, V(-0.045, 0.115 * g, 1.655))
        p.hand[s] = (c, r @ unit(V(-0.55, -0.85 * g, 0.1)), r @ V(-0.1, 0.1 * g, 1))
        p.elbow[s] = r @ V(0.35, 1.0 * g, 0.1)
    p.weapon = V(0, 0, -3)
add('Captive', a, 1.10, 1.55)
a = marching(lean=6, chest=4)
for i, p in enumerate(a):                       # or held up beside it
    t = i / N
    p.head = V(6 * S(t), 10, 0)
    for s in (0, 1):
        g = 1 - 2 * s
        c, r = chest_point(p, V(0.10, 0.30 * g, 1.66))
        p.hand[s] = (c, r @ unit(V(0.1, -0.1 * g, 1)), r @ V(0.2, -1.0 * g, 0))
        p.elbow[s] = r @ V(-0.2, 1.0 * g, -0.8)
    p.weapon = V(0, 0, -3)
add('Captive', a, 1.10, 1.55)


# ---- Riding and driving ----  the horse is horse.py's: the seat of the saddle lies at 1.545 m, the stirrups at 0.83
SEAT = 1.545


def rider(t, bob=0.0, lean=2.0, rock=0.0, reins=0.0):
    p = Pose()
    p.hips, p.hipr = V(-0.02 + 0.01 * rock * S(t), 0, SEAT + 0.105 + bob), rot(0, lean * 0.4 + rock * 2 * S(t), 1.5 * rock * K(t))
    p.spine = V(-2 * K(t) * rock, lean * 0.6 - rock * 2.5 * S(t), -1.5 * rock * K(t))
    for s in (0, 1):
        g = 1 - 2 * s
        p.foot[s], p.footr[s] = V(0.13, 0.335 * g, 0.835), V(g * 14, -9, 0)
        p.knee[s] = V(1, 0.42 * g, 0.1)
    p.hand[0] = (V(0.33 + reins, 0.055, 1.84 + bob * 0.4), V(0.75, -0.65, 0.05), V(0.25, 0.25, 1))
    p.elbow[0] = V(-0.6, 0.5, -1)
    sling(p, 1)
    return p


@move('Ride', 1.15, 1.75)
def _(t):                                       # at a walk, the right hand on the thigh
    p = rider(t, 0.012 * K(2 * t), 2, 1.0, 0.015 * S(2 * t))
    p.head = V(8 * S(t), 2, 0)
    p.hand[1] = (V(0.20, -0.20, 1.70), V(0.85, 0.35, -0.35), V(0.2, 0.7, 0.6))
    p.elbow[1] = V(-0.6, -1, -0.6)
    return p


@move('Ride', 1.15, 1.75)
def _(t):                                       # both hands at the reins, looking round
    p = rider(t, 0.012 * K(2 * t), 5, 1.0, 0.015 * S(2 * t))
    p.head = V(-20 + 26 * S(t), 3, 0)
    p.hand[1] = (V(0.32, -0.06, 1.83), V(0.75, 0.65, 0.05), V(0.25, -0.25, 1))
    p.elbow[1] = V(-0.6, -0.5, -1)
    return p


@move('RideTrot', 0.72, 2.6)
def _(t):                                       # rising to the trot
    p = rider(t, 0.035 + 0.045 * S(t), 10, 0.4, 0.01 * S(2 * t))
    p.hand[1] = (V(0.33, -0.06, 1.84), V(0.75, 0.65, 0.05), V(0.25, -0.25, 1))
    p.elbow[1] = V(-0.6, -0.5, -1)
    return p


@move('RideGallop', 0.46, 4.6)
def _(t):                                       # out of the saddle, bent over the neck
    p = rider(t, 0.075 + 0.030 * K(t), 34, 0.8, 0.10 + 0.05 * S(t))
    p.hips[0] -= 0.07
    p.head = V(0, 2, 0)
    p.hand[0] = (V(0.50 + 0.05 * S(t), 0.06, 1.86), V(0.9, -0.4, -0.1), V(0.2, 0.25, 1))
    p.hand[1] = (V(0.50 + 0.05 * S(t), -0.06, 1.86), V(0.9, 0.4, -0.1), V(0.2, -0.25, 1))
    p.elbow = [V(-0.4, 0.8, -0.8), V(-0.4, -0.8, -0.8)]
    return p


@move('Drive', 4.0)
def _(t):                                       # on a cart's box or a motorcycle: the seat at 0.75 m
    p = Pose()
    p.hips, p.hipr = V(-0.13, 0, 0.855 + 0.004 * S(3 * t)), rot(0, -4)
    p.spine = V(2 * S(t), 20 + 1.0 * S(2 * t), 0)
    for s in (0, 1):
        g = 1 - 2 * s
        p.foot[s], p.footr[s], p.knee[s] = V(0.24, 0.20 * g, 0.30), V(g * 8, 0, 0), V(0.8, 0.35 * g, 0.6)
        p.hand[s] = (V(0.33, 0.27 * g, 1.06), V(0.8, 0.15 * g, -0.1), V(0.1, -1 * g, 0.35))
        p.elbow[s] = V(-0.5, 1 * g, -0.6)
    p.head = V(12 * S(t), 4, 0)
    sling(p, 1)
    return p


@move('SitLorry', 5.0)
def _(t):                                       # on a bench, the rifle upright between the knees; the seat at 0.45 m
    p = Pose()
    b = 0.006 * S(3 * t)
    p.hips, p.hipr = V(-0.12, 0, 0.55 + b), rot(0, -4)
    p.spine = V(3 * S(t), 18 + 2 * S(2 * t), 2 * S(t))
    plant(p, 0, 0.33, 0.14), plant(p, 1, 0.30, -0.14)
    p.knee = [V(1, 0.2, 1), V(1, -0.2, 1)]
    p.weapon, p.weaponr = V(0.24, 0.0, 0.33), frame(unit(V(-0.05, 0.02, 1)), V(0, 1, 0))
    p.hold = [(V(0.52, 0, 0.0), V(1, 0, 0), unit(V(0.0, -0.8, -0.5))), (V(0.40, 0, 0.0), V(1, 0, 0), unit(V(0.0, 0.8, -0.5)))]
    p.elbow = [V(-0.4, 1, -0.8), V(-0.4, -1, -0.8)]
    p.head = V(-10 + 25 * S(t), 6, 2 * S(t))
    return p


@move('Pedal', 1.1, 4.6)
def _(t):                                       # the crank at 0.05, 0.29 with 17 cm arms, the saddle at 0.88 m
    p = Pose()
    p.hips, p.hipr = V(-0.16, 0.008 * S(t), 0.985), rot(2 * S(t), 10, 2 * S(t))
    p.spine = V(-2 * S(t), 18, -2 * S(t))
    for s in (0, 1):
        g = 1 - 2 * s
        a = -TAU * t + math.pi * s
        p.foot[s], p.footr[s], p.knee[s] = V(0.05 + 0.17 * math.cos(a) - 0.09, 0.105 * g, 0.29 + 0.17 * math.sin(a) + 0.01), V(0, 8 + 10 * math.cos(a), 0), V(1, 0.05 * g, 0.2)
        p.hand[s] = (V(0.105, 0.272 * g, 1.063), V(0.35, 0.36 * g, -0.86), V(0.9, 0, 0.36))           # on the grips, which run back from the bar: 0.09 to 0.18, 0.275, 0.98
        p.elbow[s] = V(-0.6, 0.6 * g, -0.8)
    p.head = V(4 * S(t), 2, 0)
    sling(p, 1)
    return p


# ---- At the guns ----
@move('Serve', 3.0)
def _(t):                                       # kneeling at the sight, turning a wheel with each hand
    p = kneeling(20)
    p.hips, p.hipr = V(-0.13, 0, 0.42), rot(-14, 6)
    p.spine = V(0, 16 + 1.0 * S(t), 0)
    a = TAU * t
    p.hand = [(V(0.38 + 0.05 * math.cos(a), 0.14, 0.74 + 0.05 * math.sin(a)), V(0.9, 0, -0.1), V(0, -0.4, 1)), (V(0.36, -0.13 + 0.03 * math.cos(2 * a), 0.80 + 0.03 * math.sin(2 * a)), V(0.9, 0.1, -0.1), V(0, 0.4, 1))]
    p.elbow = [V(-0.3, 1, -0.6), V(-0.3, -1, -0.6)]
    p.head = V(0, 6, 4)
    sling(p, 1)
    return p


@move('Serve', 4.0)
def _(t):                                       # crouching beside it, handing on what is needed
    p = kneeling(10)
    k = float(smooth(0.05, 0.35, t) * smooth(0.85, 0.55, t))
    p.hips, p.hipr = V(-0.13, 0, 0.42), rot(-14 - 24 * (1 - k), 6 + 8 * k)
    p.spine = V(0, 12 + 14 * k, 0)
    c = V(0.20, -0.16, 0.42) * (1 - k) + V(0.44, 0.02, 0.76) * k
    p.hand = [(c + V(0, 0.09, 0), V(0.8, -0.3, -0.2), V(0.1, 0.3, 1)), (c + V(0, -0.09, 0), V(0.8, 0.3, -0.2), V(0.1, -0.3, 1))]
    p.elbow = [V(-0.3, 1, -0.4), V(-0.3, -1, -0.4)]
    p.head = V(-24 * (1 - k), 14, 0)
    p.prop, p.propr = c + V(0.075, 0, -0.02), about(0)
    sling(p, 1)
    return p


def shell_cycle(t):
    """0 low behind, 1 at the breech."""
    return float(smooth(0.22, 0.46, t) * smooth(0.78, 0.60, t))


@move('Load', 4.0)
def _(t):                                       # turns, stoops for a round, swings it into the breech and rams it home
    p = Pose()
    k = shell_cycle(t)
    low = float(smooth(0.80, 1.0, t) + smooth(0.20, 0.0, t))
    push = float(smooth(0.42, 0.52, t) * smooth(0.64, 0.54, t))
    yaw = -52 * (1 - k)
    plant(p, 0, 0.24, 0.15, yaw=0), plant(p, 1, -0.16, -0.20, yaw=-34)
    p.hips = V(0.02 + 0.10 * push, -0.05 + 0.04 * k, 0.88 - 0.16 * low)
    p.hipr = rot(yaw * 0.5, 8 + 14 * low + 6 * push)
    p.spine = V(yaw * 0.5, 12 + 26 * low + 8 * push, 0)
    p.head = V(yaw, 16 + 10 * low, 0)
    p.knee = [V(1, 0.25, 0), V(1, -0.45, 0)]
    d = rot(yaw) @ V(1, 0, 0)
    r = 0.42 + 0.20 * push
    c = d * r + V(0, 0, 0.98 * k + (0.86 - 0.36 * low) * (1 - k))
    p.propr = rot(yaw, 0)
    p.prop = c
    l = p.propr @ V(0, 1, 0)
    p.hand = [(c - d * 0.02 + l * 0.095 - V(0, 0, 0.02), d * 0.75 - l * 0.35 - V(0, 0, 0.35), V(0, 0, 1) + d * 0.3), (c - d * 0.17 - l * 0.09, d * 0.85 + l * 0.3, V(0, 0, 1) - l * 0.2)]
    p.elbow = [V(-0.4, 0.9, -0.8), V(-0.6, -0.9, -0.5)]
    sling(p, 1)
    return p


@move('Load', 5.0)
def _(t):                                       # carries rounds up from behind: a step, a turn, hands over
    p = Pose()
    k = float(smooth(0.15, 0.40, t) * smooth(0.90, 0.65, t))
    yaw = 30 * (1 - k) - 6 * k
    plant(p, 0, 0.02 + 0.18 * k, 0.15), plant(p, 1, -0.10 + 0.04 * k, -0.15)
    p.hips, p.hipr = V(-0.02 + 0.07 * k, 0.01, 0.925 - 0.03 * k), rot(yaw * 0.5, 4 + 6 * k)
    p.spine = V(yaw * 0.5, 4 + 12 * k, 0)
    p.head = V(yaw * 1.2, 8, 0)
    d = rot(yaw) @ V(1, 0, 0)
    c = d * (0.26 + 0.18 * k) + V(0, 0, 1.13 - 0.10 * k)
    p.propr = rot(yaw + 62 * (1 - k))
    p.prop = c
    q = p.propr
    p.hand = [(c + q @ V(0.13, 0.03, -0.075), q @ V(0.3, -0.6, 0.3), q @ V(1, 0.3, 0.2)), (c + q @ V(-0.13, -0.03, -0.075), q @ V(0.3, 0.6, 0.3), q @ V(-0.2, -0.3, 1))]
    p.elbow = [V(-0.4, 1, -1), V(-0.4, -1, -1)]
    sling(p, 1)
    return p


@move('Observe', 9.0)
def _(t):                                       # standing, glasses at the eyes
    p = stand(0.2)
    y = 26 * S(t)
    p.spine += V(y * 0.45, 0, 0)
    p.head = V(y, 0, 0)
    r = rot(y)
    for s in (0, 1):
        g = 1 - 2 * s
        p.hand[s] = (V(0.015, 0, 1.575) + r @ V(0.115, 0.085 * g, -0.01), r @ unit(V(0.45, -0.28 * g, 0.85)), r @ V(-0.9, -0.2 * g, 0.4))
        p.elbow[s] = r @ V(0.1, 0.55 * g, -1)
    p.prop, p.propr = V(0.0, 0, 1.655) + r @ V(0.185, 0, 0), r
    sling(p)
    return p


@move('Observe', 9.0)
def _(t):                                       # on one knee, one hand pointing now and then
    p = kneeling(14)
    y = 22 * S(t)
    k = float(smooth(0.30, 0.42, t) * smooth(0.72, 0.60, t))
    p.spine += V(y * 0.4, 0, 0)
    p.head = V(y, 2, 0)
    c, r = chest_point(p, SHOULDER)
    d = rot(y) @ V(0.93, 0.12, 0.16)
    p.hand[0] = (c + d * 0.53 * k + V(0.24, 0.02, -0.42) * (1 - k), unit(d * k + V(0.8, -0.4, -0.3) * (1 - k)), V(0, -0.2, 1))
    p.elbow[0] = V(-0.2, 0.7, -1)
    sling(p, 1)
    p.hand[1] = (V(0.12, -0.24, 0.62), V(0.8, 0.2, -0.5), V(0.3, 0.7, 0.5))
    p.elbow[1] = V(-0.6, -1, -0.4)
    return p


# ---- Firing ----
def bolt(t, a, b):
    """The right hand between a and b: from the grip to the bolt, up, back, forward, down and back to the grip."""
    keys = [(0, (0, 0, 0)), (0.16, (0.045, -0.055, 0.020)), (0.30, (0.045, -0.040, 0.070)), (0.50, (-0.055, -0.040, 0.070)), (0.70, (0.045, -0.040, 0.070)), (0.84, (0.045, -0.055, 0.020)), (1.0, (0, 0, 0))]
    k = np.clip((t - a) / (b - a), 0, 1)
    q = V(*(np.interp(k, [u for u, _ in keys], [v[i] for _, v in keys]) for i in range(3)))
    return (RIGHT_GRIP[0] + q, RIGHT_GRIP[1], RIGHT_GRIP[2])


def kick(t, at, long=0.10):
    """The blow of a shot: sudden, then dying away."""
    return 0.0 if t < at else math.exp(-(t - at) / long) if t - at < 5 * long else 0.0


@move('FireKneel', 4.5)
def _(t):
    p = kneeling(16)
    k = kick(t, 0.30, 0.05)
    p.spine += V(-2 * k, -3 * k + 0.5 * S(t), 0)
    shoulder(p, 0.6 * S(t), 2.5 * k + 0.4 * S(2 * t), 0, at=V(0.085 - 0.03 * k, 0.045, 0.012), right=bolt(t, 0.42, 0.72))
    p.head = V(-8, 10 - 4 * k, 14)
    p.elbow = [V(0.1, 0.25, -1), V(-0.3, -1, -0.45)]
    return p


@move('FireKneel', 5.5)
def _(t):                                       # fires, then ducks and looks before the next
    p = kneeling(16)
    k, d = kick(t, 0.18, 0.045), float(smooth(0.50, 0.62, t) * smooth(0.92, 0.80, t))
    p.spine += V(-2 * k, -3 * k + 12 * d, 0)
    shoulder(p, 3 * d, 2.5 * k - 8 * d, 0, at=V(0.085 - 0.03 * k, 0.045, 0.012 - 0.06 * d), right=bolt(t, 0.27, 0.48))
    p.head = V(-8 + 16 * d, 10 - 4 * k, 14 * (1 - d))
    p.elbow = [V(0.1, 0.25, -1), V(-0.3, -1, -0.45)]
    return p


@move('FireStand', 4.5)
def _(t):
    p = Pose()
    plant(p, 0, 0.24, 0.10, yaw=-20), plant(p, 1, -0.20, -0.13, yaw=-62)
    k = kick(t, 0.30, 0.05)
    p.hips, p.hipr = V(0.0 - 0.012 * k, 0, 0.925), rot(-46, 2)
    p.spine = V(12, 5 - 3 * k, 3)
    p.knee = [V(1, -0.1, 0), V(0.8, -0.7, 0)]
    shoulder(p, 0.6 * S(t), 2.5 * k + 0.4 * S(2 * t), 0, at=V(0.085 - 0.03 * k, 0.045, 0.02), right=bolt(t, 0.42, 0.72))
    p.head = V(-6, 8 - 4 * k, 14)
    p.elbow = [V(0.2, 0.2, -1), V(-0.2, -1, -0.15)]
    return p


@move('FireProne', 5.0)
def _(t):
    p = lying(14, 24)
    k = kick(t, 0.30, 0.05)
    p.hips -= V(0.012 * k, 0, 0)
    prone_aim(p, 0.8 * S(t), 2.0 * k + 0.3 * S(2 * t), right=bolt(t, 0.42, 0.72))
    p.headr = rot(-4, 8 - 4 * k, 12)
    return p


@move('FireProne', 6.0)
def _(t):
    p = lying(24, 26)
    f = rot(-24)
    lay_leg(p, 1, f @ V(-0.8, -0.75, 0), 0.24, toes=f @ V(-0.5, -1, -0.1), knee=f @ V(0.6, -1, 0))
    k = kick(t, 0.15, 0.04)
    p.hips -= V(0.012 * k, 0, 0)
    prone_aim(p, 3 * S(t), 2.0 * k, right=bolt(t, 0.24, 0.50))
    p.headr = rot(-4 + 10 * float(smooth(0.55, 0.65, t) * smooth(0.95, 0.85, t)), 7 - 4 * k, 12)
    return p


# A machine gun on its bipod: the muzzle lies ahead, the left hand holds the butt into the shoulder
LEFT_BUTT = (V(-0.20, 0.0, 0.035), V(-0.9, 0.3, 0), unit(V(0.1, -0.3, -1)))


@move('FireLmg', 3.0)
def _(t):                                       # two bursts
    p = lying(6, 24)
    b = float((0.05 < t < 0.38) or (0.55 < t < 0.75))
    j = b * 0.006 * (-1) ** int(t * N)
    p.hips -= V(abs(j), 0, 0)
    prone_aim(p, 1.5 * S(t) + j * 60, 0.5 + j * 70)
    p.hold[0] = LEFT_BUTT
    p.headr = rot(-2, 8, 10)
    p.elbow = [V(0.3, 0.7, -1), V(0.0, -0.55, -1)]
    return p


# ---- Other work ----
def grenade_pose(kind):
    p = Pose()
    if kind == 'ready':
        plant(p, 0, 0.20, 0.12), plant(p, 1, -0.18, -0.14, yaw=-40)
        p.hips, p.hipr, p.spine = V(-0.01, 0, 0.90), rot(-14, 6), V(-4, 8, 0)
        hand, way = V(0.18, -0.20, 1.10), V(0.7, 0.5, 0.3)
    elif kind == 'back':
        plant(p, 0, 0.34, 0.14, pitch=-14, yaw=0, on='heel'), plant(p, 1, -0.24, -0.14, yaw=-60)
        p.hips, p.hipr, p.spine = V(-0.10, -0.03, 0.875), rot(-46, -8), V(-24, -12, 4)
        hand, way = V(-0.52, -0.42, 1.36), V(-0.8, -0.3, 0.3)
    elif kind == 'over':
        plant(p, 0, 0.38, 0.14, yaw=0), plant(p, 1, -0.24, -0.14, pitch=24, yaw=-30, on='ball')
        p.hips, p.hipr, p.spine = V(0.10, 0, 0.885), rot(-6, 8), V(6, 8, 0)
        hand, way = V(0.10, -0.33, 1.92), V(0.2, 0.1, 1)
    else:
        plant(p, 0, 0.40, 0.14, yaw=0), plant(p, 1, -0.10, -0.14, pitch=46, yaw=-14, on='ball')
        p.hips, p.hipr, p.spine = V(0.22, 0.02, 0.86), rot(12, 20), V(20, 26, 0)
        hand, way = V(0.62, -0.02, 1.12), V(0.8, 0.2, -0.6)
    p.head = V(0, 4, 0)
    p.hand[1] = (hand, way, V(0.3, 0.5, 0.8) if kind != 'back' else V(0.4, 0.2, 0.9))
    p.elbow[1] = V(-0.2, -1, 0.1) if kind in ('back', 'over') else V(-0.6, -0.8, -0.5)
    c, r = chest_point(p, V(0.20, 0.23, 1.02))
    p.weapon, p.weaponr = c - about(-10, 14) @ V(0.17, 0, 0), about(-10, 14)
    p.hold[0] = (V(0.17, 0, 0), V(1, 0, 0), V(0, -1, 0))
    p.elbow[0] = V(-0.7, 0.8, -0.4)
    p.prop_on, p.prop, p.propr = HAND + 4, WRIST * MIR + ARM_DIR * MIR * GRIP + V(0, 0.03, 0), rot(0, -80)
    return p


def throwing():
    r, b, o, f = (grenade_pose(k) for k in ('ready', 'back', 'over', 'follow'))
    keyed('Throw', 2.2, [(0, r), (0.12, r), (0.40, b), (0.50, b, 'line'), (0.60, o, 'fall'), (0.72, f, 'line'), (0.80, f), (1.0, r)], loop=False)


throwing()


def digging(t):
    """Thrust, lever, lift and throw to the left. The spade is the thing in `prop`: its grip at the origin, its blade along x."""
    p = Pose()
    k = lambda *q: float(np.interp(t, [0, 0.18, 0.30, 0.45, 0.62, 0.74, 1.0], q))
    plant(p, 0, 0.20, 0.17, yaw=20), plant(p, 1, -0.12, -0.17, yaw=-20)
    p.knee = [V(1, 0.35, 0), V(1, -0.35, 0)]
    p.hips, p.hipr = V(k(0.02, 0.06, 0.05, 0.0, -0.02, 0, 0.02), 0, k(0.84, 0.76, 0.74, 0.80, 0.86, 0.87, 0.84)), rot(k(-5, -8, -8, 0, 24, 26, -5), k(20, 28, 28, 22, 12, 12, 20))
    p.spine = V(k(-6, -8, -8, 0, 26, 28, -6), k(26, 36, 38, 32, 16, 14, 26), 0)
    p.head = V(k(0, 0, 0, 4, 40, 40, 0), k(26, 30, 30, 26, 14, 14, 26), 0)
    p.prop = V(k(0.20, 0.32, 0.28, 0.30, 0.22, 0.24, 0.20), k(-0.20, -0.14, -0.14, -0.12, 0.08, 0.10, -0.20), k(0.86, 0.66, 0.60, 0.70, 0.92, 0.95, 0.86))
    p.propr = about(k(12, 6, 6, 10, 70, 78, 12), k(-46, -56, -40, -14, 6, 18, -46))
    p.onprop = [True, True]
    p.hold = [(V(0.25, 0, 0), V(1, 0, 0), unit(V(0, -0.5, 0.85))), (V(0, 0, 0), V(1, 0, 0), unit(V(0, 0.5, -0.85)))]
    p.elbow = [V(-0.4, 1, -0.6), V(-0.5, -1, 0.0)]
    sling(p, 1)
    return p


MOVES['Dig'] = [Move([digging(i / N) for i in range(N)], 3.2)]


# One man carries another across his shoulders; both walk through the same round, from the same place on the ground
a = marching(lean=16, crouch=0.05, sway=0.024, tip=3.5, chest=2, duty=0.64, ahead=0.38, metres=1.30)
carried = []
for i, p in enumerate(a):
    t = i / N
    p.head = V(0, 10, 0)
    c, r = chest_point(p, V(0.19, 0.19, 1.24))
    p.hand[0] = (c, r @ unit(V(0.3, -0.7, 0.3)), r @ V(0.2, 0.2, 1))
    c, r = chest_point(p, V(0.21, -0.17, 1.26))
    p.hand[1] = (c, r @ unit(V(0.3, 0.7, 0.3)), r @ V(0.2, -0.2, 1))
    p.elbow = [V(-0.3, 1, -0.8), V(-0.3, -1, -0.8)]
    p.weapon = V(0, 0, -3)
    q = Pose()                                  # he lies face down across the shoulders, his head to the left
    q.hips, r = chest_point(p, V(-0.075, -0.12, 1.625))
    x = unit(r @ V(0.10, 0, -1))
    z = unit(V(0, 1, -0.10) - x * (V(0, 1, -0.10) @ x))
    q.hipr = np.stack([x, np.cross(z, x), z], 1)
    q.spine = V(0, 26, 0)
    q.headr = q.hipr @ rot(20, 55 + 2 * S(2 * t))
    for s in (0, 1):
        g = 1 - 2 * s
        hip = q.hips + q.hipr @ (JOINT[THIGH + LEG[s]] - JOINT[HIPS])
        q.foot[s], q.knee[s] = hip + V(0.10 + 0.05 * g, -0.30, -0.60), V(0.7, -0.8, 0.2)
        toe, up = unit(V(0.2, -0.3, -1)), unit(V(0.3, -1, 0.3))
        up = unit(up - toe * (up @ toe))
        q.footm[s] = np.stack([toe, np.cross(up, toe), up], 1)
        c2, _ = chest_point(q, SHOULDER * V(1, g, 1))
        w = 0.02 * S(2 * t + 0.1)
        q.hand[s] = (c2 + V(0.14 + 0.06 * g + w, 0.03, -0.50), None, V(0, 1, 0.1))
        q.elbow[s] = V(-0.3, 1, -0.1)
    q.weapon = V(0, 0, -3)
    carried.append(q)
add('Carry', a, 1.25, 1.30)
add('Carried', carried, 1.25, 1.30)


# ---- Giving up, getting out ----
def surrender():
    up = MOVES['HandsUp'][0].poses[0]
    ready = MOVES['Stand'][0].poses[0]
    low = stand(0.2)                            # bends and lets the rifle go
    low.hips, low.hipr, low.spine = V(-0.05, 0, 0.80), rot(0, 14), V(0, 26, 0)
    low.head = V(0, -4, 0)
    hold(low, V(0.26, -0.14, 0.66), 66, -4, 0)
    low.elbow = ready.elbow
    free = low.copy()
    free.hips, free.spine = V(-0.03, 0, 0.88), V(0, 14, 0)
    free.hold = [None, None]
    free.hand = [(V(0.32, 0.30, 0.98), V(0.8, 0.3, 0.3), V(0, -0.3, 1)), (V(0.32, -0.30, 0.98), V(0.8, -0.3, 0.3), V(0, 0.3, 1))]
    free.weapon, free.weaponr = V(0.42, -0.18, 0.05), about(70, 0, 88)
    end = up.copy()
    end.weapon, end.weaponr = free.weapon, free.weaponr
    keyed('Surrender', 2.6, [(0, ready), (0.32, low), (0.52, free, 'line'), (0.95, end), (1, end)])


surrender()


def climbing():
    """Out of a hatch 1.7 m up, over the side to the left and down: begins waist deep in the hatch at the origin, ends 1.9 m to the left."""
    d = V(0, 0, 0.95)
    def at(p, off):
        p.hips = p.hips + off
        for s in (0, 1):
            p.foot[s] = p.foot[s] + off
            w, f, th = p.hand[s]
            p.hand[s] = (w + off, f, th)
        return p
    a = stand(0)
    a.hand = [(V(0.10, 0.40 * g, 0.86), V(0.4, 0.8 * g, -0.4), V(1, -0.3 * g, 0)) for g in (1, -1)]
    a = at(a, d)
    b = stand(0)                                # pushes himself up and sits on the rim
    b.hips, b.hipr, b.spine = V(-0.05, 0.25, 0.93), rot(60, 10, 0), V(0, 20, 0)
    b.foot, b.footr = [V(0.15, 0.75, 0.30), V(0.20, 0.45, 0.25)], [V(80, 0, 0), V(80, 0, 0)]
    b.knee = [V(0, 1, 0.8), V(0.4, 1, 0.8)]
    b.hand = [(V(-0.32, 0.36, 0.90), V(-0.3, 0.6, -0.7), V(0.8, 0.5, 0)), (V(0.25, 0.05, 0.92), V(0.6, 0.3, -0.7), V(0, 1, 0))]
    b = at(b, d - V(0, 0, 0.13))
    c = stand(0)                                # jumps
    c.hips, c.hipr, c.spine = V(0, 1.35, 1.50), rot(80, 16), V(0, 14, 0)
    c.foot, c.footr = [V(-0.12, 1.42, 0.62), V(0.12, 1.36, 0.70)], [V(85, 20, 0), V(75, 24, 0)]
    c.knee = [V(-0.2, 1, 0.2), V(0.2, 1, 0.2)]
    c.hand = [(V(-0.45, 1.45, 1.70), None, V(0, 1, 0)), (V(0.45, 1.40, 1.72), None, V(0, 1, 0))]
    e = stand(0)                                # lands in a crouch
    e.hips, e.hipr, e.spine = V(0, 1.80, 0.62), rot(82, 26), V(0, 22, 0)
    e.foot, e.footr = [V(-0.13, 1.95, 0), V(0.13, 1.86, 0)], [V(98, 0, 0), V(70, 0, 0)]
    e.knee = [V(-0.3, 1, 0.3), V(0.3, 1, 0.3)]
    e.hand = [(V(-0.30, 2.15, 0.55), None, V(0, 1, 0)), (V(0.32, 2.12, 0.62), None, V(0, 1, 0))]
    f = stand(0)
    f.hips, f.hipr, f.spine = V(0, 1.92, 0.90), rot(84, 10), V(0, 10, 0)
    f.foot, f.footr = e.foot, e.footr
    f.head = V(84, 0, 0)
    f.hand = [(V(-0.27, 1.98, 0.86), None, V(0, 1, 0)), (V(0.27, 1.98, 0.86), None, V(0, 1, 0))]
    b.head, c.head, e.head = V(60, 6, 0), V(82, 12, 0), V(82, 10, 0)
    for q in (a, b, c, e, f):
        q.weapon = V(0, 0, -3)
        for s in (0, 1):
            q.elbow[s] = q.hipr @ V(-0.8, 0.5 * (1 - 2 * s), -0.2)
    keyed('ClimbOut', 2.6, [(0, a), (0.36, b), (0.44, b, 'line'), (0.62, c, 'fall'), (0.74, e, 'fall'), (0.80, e), (1, f)])


climbing()


# ---- Hit ----  sober: the body gives way and lies still. The last pose is the one that stays.
def falls():
    start = MOVES['Advance'][0].poses[7]
    st2 = MOVES['Advance'][1].poses[2]

    # Backwards: thrown back, sits down, lies on his back.
    a = start.copy()
    a.hips, a.hipr, a.spine = V(-0.10, 0, 0.84), rot(10, -8), V(8, -12, 4)
    a.head = V(6, -14, 0)
    a.hold[0] = None
    a.hand[0] = (V(0.15, 0.55, 1.30), None, V(0.4, 0, 1))
    b = a.copy()
    b.hips, b.hipr, b.spine = V(-0.42, 0.02, 0.22), rot(8, -30), V(0, 4, 0)
    b.knee = [V(1, 0.2, 1), V(1, -0.3, 1)]
    b.head = V(4, 4, 0)
    b.hold = [None, None]
    b.hand = [(V(-0.60, 0.50, 0.35), None, V(0, 0.4, 1)), (V(-0.20, -0.55, 0.40), None, V(0, -0.4, 1))]
    b.weapon, b.weaponr = V(0.10, -0.55, 0.25), about(20, -5, 60)
    for hands, legs, look in (((V(-0.72, 0.62, 0.055), V(-0.55, -0.52, 0.055)), 0, 24), ((V(-1.30, 0.47, 0.055), V(-0.60, -0.16, 0.235)), 1, -40)):
        c = Pose()
        c.open = [0.85, 0.75]
        c.hips, c.hipr, c.spine = V(-0.42, 0.02, 0.115), rot(6, -90), V(0, 3, 0)
        c.headr = rot(6, -84) @ rot(look, 0, 0)
        c.hand = [(hands[0], None, V(0.3, 0, 1)), (hands[1], None, V(0.6, 0.2, 0.2))]
        c.elbow = [V(-0.2, 1, -0.3), V(0.2, -1, -0.3)]
        if legs == 0:
            lay_leg(c, 0, V(1, 0.25, 0), 0.03, toes=V(0.45, 0.75, 0.55), sole=V(1, 0.1, -0.2), knee=V(0, 0.6, 1))
            lay_leg(c, 1, V(1, -0.30, 0), 0.16, toes=V(0.3, -0.8, 0.45), sole=V(1, -0.1, -0.2), knee=V(0.1, -0.7, 0.6))
        else:
            lay_leg(c, 0, V(1, 0.05, 0), 0.02, toes=V(0.4, 0.6, 0.7), sole=V(1, 0.1, -0.2), knee=V(0, 0.6, 1))
            lay_leg(c, 1, V(1, 0.10, 0), 0.30, toes=V(0.8, 0.1, 0.4), sole=V(0.4, 0, -1), knee=V(0.1, -0.25, 1))
        c.weapon, c.weaponr = V(0.02, -0.72, 0.045), about(28, 0, 88)
        keyed('FallBack_', 1.5, [(0, start), (0.14, a), (0.48, b, 'fall'), (0.66, c, 'fall'), (1, c)])

    # Forwards: the knees give way, then he falls on his face.
    for v in (0, 1):
        a = st2.copy()
        a.hips, a.hipr, a.spine = V(0.10, 0, 0.62), rot(-8 + 16 * v, 14), V(0, 26, 0)
        plant(a, 0, 0.20, 0.13, pitch=20, on='ball'), plant(a, 1, -0.30, -0.14, pitch=60, on='ball')
        a.head = V(0, 30, 0)
        a.weapon = a.weapon + V(0.10, 0, -0.30)
        c = Pose()
        c.open = [0.85, 0.75]
        g = 1 - 2 * v
        c.hips, c.hipr, c.spine = V(-0.10, 0, 0.115), rot(-6 * g, 89), V(0, -1, 0)
        c.headr = rot(-6 * g) @ rot(42 * g, 84, 0)
        if v == 0:
            c.hand = [(V(0.86, 0.34, 0.05), None, V(0, -0.5, 1)), (V(0.05, -0.38, 0.05), None, V(0, 1, 0.3))]
        else:
            c.hand = [(V(0.34, 0.12, 0.05), V(0.6, -0.6, 0), V(0.5, 0, 0.8)), (V(0.92, -0.29, 0.05), None, V(0, 0.5, 1))]
        c.elbow = [V(0.2, 1, 0), V(0, -1, 0.2)]
        lay_leg(c, 0, V(-1, 0.20 + 0.1 * v, 0), 0.02 + 0.12 * v, toes=V(-0.4, 1, -0.1))
        lay_leg(c, 1, V(-1, -0.12, 0), 0.10 - 0.08 * v, toes=V(-0.5, -1, -0.1))
        c.weapon, c.weaponr = V(0.52, -0.42 * g, 0.045), about(-32 * g, 0, 88)
        keyed('FallFront', 1.5, [(0, st2), (0.32, a, 'fall'), (0.62, c, 'fall'), (1, c)])

    # To the side, folding up.
    for v in (0, 1):
        g = -1 if v == 0 else 1                 # to the right, to the left
        s0 = start if v == 0 else st2
        a = s0.copy()
        a.hips, a.hipr, a.spine = V(0.0, 0.06 * g, 0.66), rot(0, 10, -8 * g), V(0, 22, -14 * g)
        plant(a, 0, 0.10, 0.13, pitch=10, on='ball'), plant(a, 1, -0.12, -0.14, pitch=30, on='ball')
        a.head = V(-10 * g, 24, -20 * g)
        c = Pose()
        c.open = [0.85, 0.75]
        c.hips, c.hipr, c.spine = V(-0.10, 0.10 * g, 0.165), lie_frame(V(0.35, g, 0), V(1, -0.35 * g, -0.25)), V(0, 22, 0)
        c.headr = lie_frame(V(0.7, g, -0.10), V(1, -0.6 * g, -0.45))
        up, lo = (0, 1) if v == 0 else (1, 0)
        for s, bend, y, x in ((up, 0.34, -0.75, 0.62), (lo, 0.18, -0.95, 0.30)):
            lay_leg(c, s, V(x, y * g, 0), bend, toes=V(1, -0.2 * g, -0.1), sole=V(-0.1, -g, 0), z=0.05 if s == lo else 0.10, knee=V(1, 0.5 * g, 0.1))
        c.hand[lo] = (V(0.52, 0.52 * g, 0.05), None, V(0, g, 0.4))
        c.hand[up] = (V(0.38, 0.30 * g, 0.07), None, V(0.3, g, 0.5))
        c.elbow = [V(0.3, 0, 0.6), V(0.3, 0, 0.6)]
        c.weapon, c.weaponr = V(0.62, 0.10 * g, 0.045), about(60 * g, 0, 88)
        keyed('FallSide', 1.6, [(0, s0), (0.34, a, 'fall'), (0.62, c, 'fall'), (1, c)])


falls()


# ---- With horses ----
a = marching(lean=4)
for i, p in enumerate(a):                       # leads a horse that walks on his right, the hand under its chin
    t = i / N
    p.head = V(-6 + 5 * S(t), 3, 0)
    p.hand[1] = (V(0.30, -0.42, 1.38 + 0.015 * S(2 * t)), V(0.6, -0.55, 0.5), V(0, 0.4, 0.9))
    p.elbow[1] = V(-0.6, -0.5, -1)
    sling(p, 1)
arms(a, (0,), 20)
add('LeadHorse', a, 1.10, 1.55)


# ---- Hauling, carrying, signs ----
a = marching(lean=30, crouch=0.07, duty=0.66, ahead=0.30, metres=1.20, push=58, strike=8, sway=0.02, chest=3)
for i, p in enumerate(a):                       # on the drag rope of a gun, which runs over the shoulder: the rope's end is `prop`, x backwards
    t = i / N
    p.head = V(0, 12, 0)
    c, r = chest_point(p, V(0.16, -0.05, 1.30))
    p.hand[0] = (c, unit(r @ V(0.2, -0.6, 0.6)), r @ V(-0.3, 0.3, 0.8))
    c, r = chest_point(p, V(0.17, -0.15, 1.16))
    p.hand[1] = (c, unit(r @ V(0.2, 0.6, 0.6)), r @ V(-0.3, -0.3, 0.8))
    p.elbow = [V(-0.5, 0.9, -0.8), V(-0.5, -0.9, -0.8)]
    p.prop, r = chest_point(p, V(-0.02, -0.17, 1.47))
    p.propr = about(180, -14)
    sling(p, 1)
add('PullGun', a, 1.35, 1.20)

for end in (0, 1):                              # a stretcher: the man in front, the man behind; the poles are at 0.72 m, 1.05 m from each man's middle to the cloth
    a = marching(lean=6 if end == 0 else 4, crouch=0.02, duty=0.64, ahead=0.34, metres=1.30, chest=0, yaws=3)
    if end:                                     # out of step, so that it does not swing
        a = a[N // 2:] + a[:N // 2]
    for i, p in enumerate(a):
        t = i / N
        p.head = V(6 * S(t), 4 if end == 0 else 14, 0)
        for s in (0, 1):
            g = 1 - 2 * s
            p.hand[s] = (V(-0.06 if end == 0 else 0.12, 0.27 * g, 0.855), V(-0.08 if end == 0 else 0.15, 0, -1), V(1, 0, 0))
            p.elbow[s] = V(-1, 0.3 * g, 0)
        p.prop = V(-1.12 if end == 0 else 1.14, 0, 0.855)       # the middle of the stretcher
        sling(p, 1)
    add('StretcherCarry', a, 1.15, 1.30)

def on_stretcher(t):
    """The man on it: played at the same place and phase as the man in front."""
    p = Pose()
    z = 0.855 + 0.008 * K(2 * t)
    p.hips, p.hipr, p.spine = V(-1.22, 0, z + 0.115), rot(180, -90), V(0, 3, 0)
    p.headr = rot(180, -84) @ rot(18 + 2 * S(t), 0, 0)
    for s in (0, 1):
        g = 1 - 2 * s
        lay_leg(p, s, V(-1, -0.10 * g, 0), 0.03 + 0.03 * s, toes=V(-0.4, -0.7 * g, 0.6), sole=V(-1, 0, -0.2), z=z + 0.055, knee=V(0, -0.4 * g, 1))
    p.hand = [(V(-1.10, -0.02, z + 0.26), V(-0.5, 0.8, -0.1), V(0.3, 0, 1)), (V(-1.18, 0.20, z + 0.05), V(-1, 0.1, 0), V(0, 0, 1))]
    p.elbow = [V(0.2, -1, -0.3), V(0.2, 1, -0.3)]
    p.weapon = V(0, 0, -3)
    return p


MOVES['OnStretcher'] = [Move([on_stretcher(i / N) for i in range(N)], 1.15, 1.30)]

a = marching(lean=12, crouch=0.035, duty=0.63, ahead=0.37, metres=1.40, sway=0.022, chest=3)
for i, p in enumerate(a):                       # a machine gun, a tube or a base plate on the right shoulder (`weapon` lies along x there), the left arm out for balance
    t = i / N
    p.head = V(8, 6, -8)
    c, r = chest_point(p, V(0.02, -0.175, 1.565))
    p.weapon, p.weaponr = c, about(4, 6)
    p.hand[1] = (c + V(0.20, -0.02, -0.03), V(0.2, 0.3, 0.9), V(-0.9, 0, 0.3))
    p.elbow[1] = V(0.2, -0.6, -1)
arms(a, (0,), 18, 6, 26)
add('CarryHeavy', a, 1.12, 1.40)


def pointing():
    r = stand(0.3)
    sling(r, 1)
    r.hand[1] = (V(0.135, -0.20, 1.00), V(0.45, 0.6, -0.5), V(0.3, 0.2, 0.9))
    r.elbow[1] = V(-0.5, -1, -0.2)
    swing(r, 0, 3, 14)
    a = r.copy()
    a.spine, a.head = V(-12, 4, -2), V(6, 0, 0)
    a.hipr = rot(-4, 4)
    c, _ = chest_point(a, SHOULDER)
    d = unit(V(1, 0.10, 0.10))
    a.hand[0], a.elbow[0] = (c + d * 0.545, d, V(0.1, -0.2, 1)), V(-0.1, 0.8, -1)
    keyed('Point', 3.2, [(0, r), (0.18, a), (0.36, a), (0.42, mix(r, a, 0.90)), (0.48, a), (0.72, a), (1, r)])
    b = r.copy()                                # the arm straight up, then dropped: the sign to go
    b.spine, b.head = V(0, -2, 4), V(-14, -2, 0)
    c, _ = chest_point(b, SHOULDER)
    b.hand[0], b.elbow[0] = (c + V(0.02, 0.05, 0.56), V(0, 0, 1), V(0, -1, 0)), V(0.3, 1, 0)
    keyed('RaiseArm', 2.4, [(0, r), (0.22, b), (0.60, b), (0.80, r, 'fall'), (1, r)])


pointing()


def emplacing():
    """Brings a light machine gun into action: out of a run down on the knees, the gun set on its legs, then flat behind it."""
    run = MOVES['Run'][0].poses[2]
    a = kneeling(26)
    a.hips = V(0.02, 0, 0.44)
    c, r = chest_point(a, V(0.28, -0.10, 1.02))
    hold(a, c, 20, -12, 4)
    a.elbow = [V(-0.2, 0.8, -1), V(-0.4, -1, -0.5)]
    a.head = V(0, 8, 0)
    d = MOVES['FireLmg'][0].poses[12].copy()
    b = d.copy()                                # on hands and knees over the gun
    b.hips, b.hipr = V(-0.35, 0, 0.35), rot(-8, 62)
    b.spine = V(0, 4, 0)
    b.headr = rot(0, 6, 4)
    for s in (0, 1):
        g = 1 - 2 * s
        b.footm[s] = None
        plant(b, s, -0.98, 0.15 * g, pitch=78, yaw=8 * g, on='ball')
        b.knee[s] = V(1, 0.1 * g, -0.8)
    b.bipod = 1.0
    b.hold[0] = LEFT_AIM
    keyed('Emplace', 3.4, [(0, run), (0.22, a, 'fall'), (0.42, a), (0.60, b), (0.68, b), (0.88, d), (1, d)])


emplacing()


# ---- Crews in their places ----  the origin is the PLACE, x the way it points: the middle of a hatch at the height of its rim, or the middle of a seat on its top
def seated(y=0.0, lean=-6, slump=14):
    p = Pose()
    p.hips, p.hipr, p.spine = V(0.02, y, 0.105), rot(0, lean), V(0, slump, 0)
    sling(p, 1)
    p.weapon = V(0, 0, -3)
    return p


@move('Hatch', 9.0)
def _(t):                                       # the commander stands in his hatch to the belt, hands on the rim, looks from side to side
    p = Pose()
    y = 38 * S(t)
    p.hips, p.hipr, p.spine = V(-0.02, 0, -0.06), rot(y * 0.2), V(y * 0.35, 5 + 0.8 * S(3 * t), 0)
    p.head = V(y, 1, 0)
    for s in (0, 1):
        g = 1 - 2 * s
        p.foot[s] = V(0, 0.09 * g, -1.015)
        p.hand[s] = (V(0.20, 0.27 * g, 0.075), V(0.7, 0.35 * g, -0.45), V(0.5, -0.8 * g, 0.2))
        p.elbow[s] = V(-0.6, 0.9 * g, 0.1)
    p.weapon = V(0, 0, -3)
    return p


@move('Hatch', 8.0)
def _(t):                                       # with glasses at the eyes
    p = Pose()
    y = 20 * S(t)
    p.hips, p.spine, p.head = V(-0.02, 0, -0.06), V(y * 0.6, 3, 0), V(y, 0, 0)
    r = rot(y)
    for s in (0, 1):
        g = 1 - 2 * s
        p.foot[s] = V(0, 0.09 * g, -1.015)
        c, _r = chest_point(p, V(0.02, 0, 1.585))
        p.hand[s] = (c + r @ V(0.115, 0.085 * g, -0.01), r @ unit(V(0.45, -0.28 * g, 0.85)), r @ V(-0.9, -0.2 * g, 0.4))
        p.elbow[s] = r @ V(0.1, 0.55 * g, -1)
    p.prop, p.propr = c + r @ V(0.185, 0, 0.07), r
    p.weapon = V(0, 0, -3)
    return p


@move('DriveCar', 5.0)
def _(t):                                       # a lorry or car: feet ahead and down, both hands on the wheel (its middle at 0.42, 0, 0.33)
    p = seated()
    a = 9 * S(t) + 4 * S(3 * t)                 # small turns of the wheel
    for s in (0, 1):
        g = 1 - 2 * s
        p.foot[s], p.footr[s], p.knee[s] = V(0.62, 0.14 * g, -0.33), V(6 * g, -24, 0), V(0.5, 0.25 * g, 1)
        q = math.radians(90 * g + a)
        p.hand[s] = (V(0.33 + 0.05 * math.cos(q), 0.19 * math.sin(q), 0.335 + 0.10 * math.cos(q)), V(0.85, -0.1 * g, 0.2), V(0.25, -0.45 * g, 0.85))
        p.elbow[s] = V(-0.5, 0.8 * g, -0.8)
    p.head = V(9 * S(t + 0.2), 3, 0)
    return p


@move('SitSeat', 7.0)
def _(t):                                       # beside the driver, in a sidecar, on a gun or limber: hands on the knees
    p = seated(slump=17 + S(2 * t))
    for s in (0, 1):
        g = 1 - 2 * s
        p.foot[s], p.knee[s] = V(0.43, 0.13 * g, -0.42), V(0.6, 0.2 * g, 1)
        p.hand[s] = (V(0.30, 0.15 * g, 0.115), V(0.85, -0.1 * g, -0.45), V(0.2, -0.75 * g, 0.6))
        p.elbow[s] = V(-0.4, 1.0 * g, -0.4)
    p.head = V(-12 + 24 * S(t), 5, 0)
    return p


@move('LaySeat', 4.0)
def _(t):                                       # the layer on the seat of a gun: eye at the sight, a hand on each wheel
    p = seated(lean=2, slump=20)
    a = TAU * t
    for s in (0, 1):
        g = 1 - 2 * s
        p.foot[s], p.knee[s] = V(0.40, 0.17 * g, -0.42), V(0.6, 0.35 * g, 1)
    p.hand[0] = (V(0.36 + 0.06 * math.cos(a), 0.17, 0.33 + 0.06 * math.sin(a)), V(0.9, -0.1, 0.0), V(0, -0.5, 1))
    p.hand[1] = (V(0.36, -0.17, 0.33 + 0.02 * S(2 * t)), V(0.9, 0.1, 0.0), V(0, 0.5, 1))
    p.elbow = [V(-0.3, 1, -0.7), V(-0.3, -1, -0.7)]
    p.head = V(0, 6, 5)
    return p


# ---- The machine gunner's own ----  what differs from the rifleman's because of the gun; its strap goes with it
def on_shoulder(p, t):
    """The gun lies on the right shoulder, the barrel ahead and a little down, the hand on the jacket of the barrel."""
    c, r = chest_point(p, V(-0.005, -0.172, 1.545))
    p.weaponr, p.weapon_on = r @ about(5, -9 + 1.5 * S(2 * t), 0), -1
    p.weapon = c - p.weaponr @ V(0.10, 0, 0.025)
    p.hold[1] = (V(0.43, 0, 0.085), unit(V(0.9, 0.0, -0.3)), unit(V(-0.15, 0.25, -1)))
    p.elbow[1] = V(0.35, -0.7, -1)


a = marching(lean=8, sway=0.020)
for i, p in enumerate(a):
    t = i / N
    on_shoulder(p, t)
    p.head = V(6, 5, -6)
arms(a, (0,), 21)
p = None
add('MarchLmg', a, 1.10, 1.55)
a = marching(lean=7, chest=4)
for i, p in enumerate(a):                       # the gun before the body on its strap over the left shoulder, both hands resting on it
    t = i / N
    c, r = chest_point(p, V(0.215, -0.14, 1.055))
    p.weapon, p.weaponr, p.weapon_on = c, r @ about(38, 8 + 1.5 * S(2 * t), 0), -1
    p.hold = [LEFT_AIM, RIGHT_GRIP]
    p.strap = (V(-0.165, -0.080, 1.180), V(-0.158, 0.062, 1.375), V(0.020, 0.112, 1.506))
    p.head = V(5 * S(t), 7, 0)
    p.elbow = [V(-0.4, 0.8, -0.8), V(-1, -0.6, -0.4)]
add('MarchLmg', a, 1.10, 1.55)


@move('StandLmg', 8.0)
def _(t):                                       # the gun on its strap, a hand on the grip
    p = stand(-0.4 + 0.3 * S(t))
    p.spine += V(3 * S(t), 0.8 * S(2 * t), 0)
    p.head = V(-10 + 26 * S(t), 3, 0)
    c, r = chest_point(p, V(0.205, -0.15, 1.03))
    p.weapon, p.weaponr = c, r @ about(34, 2)
    p.hold = [LEFT_AIM, RIGHT_GRIP]
    p.strap = (V(-0.165, -0.080, 1.180), V(-0.158, 0.062, 1.375), V(0.020, 0.112, 1.506))
    p.elbow = [V(-0.4, 0.8, -0.8), V(-1, -0.6, -0.4)]
    return p


@move('StandLmg', 9.0)
def _(t):                                       # on the shoulder, waiting
    p = stand(0.5 + 0.2 * S(t))
    p.spine += V(2 * S(t), 1, 0)
    on_shoulder(p, t)
    p.head = V(14 + 14 * S(t), 3, -4)
    swing(p, 0, 4 + 2 * S(t), 14)
    return p


a = advancing(lean=18)
for i, p in enumerate(a):                       # goes forward with the gun at the hip, ready to throw himself down
    t = i / N
    p.head = V(8 * S(t), 3, 0)
    c, r = chest_point(p, V(0.205, -0.15, 1.03))
    p.weapon, p.weaponr = c + V(0, 0, 0.008 * K(2 * t)), about(16 + 2 * S(t), 2)
    p.hold = [LEFT_AIM, RIGHT_GRIP]
    p.strap = (V(-0.165, -0.080, 1.180), V(-0.158, 0.062, 1.375), V(0.020, 0.112, 1.506))
    p.elbow = [V(-0.4, 0.7, -0.9), V(-1, -0.6, -0.3)]
add('AdvanceLmg', a, 1.05, 1.55)


# ---- Open and closed hands ----  where a movement does not say it itself; hands on a grip are closed anyway
for names, much in ((('HandsUp', 'Captive', 'Hug', 'LieDown', 'Warm', 'Groom', 'Carried', 'OnStretcher'), 0.9), (('Talk', 'SitDown', 'SitSeat', 'ClimbOut', 'Hatch', 'Sleep'), 0.65),
                    (('Ride', 'RideTrot', 'RideGallop', 'Drive', 'Pedal', 'DriveCar', 'Serve', 'LaySeat', 'StretcherCarry', 'Observe', 'PullGun', 'LeadHorse', 'Eat', 'Throw', 'CarryHeavy'), 0.0)):
    for name in names:
        for m in MOVES[name]:
            for p in m.poses:
                p.open = [much, much]
for name in ('Point', 'RaiseArm'):
    for m in MOVES[name]:
        for p in m.poses:
            p.open = [0.9, 0.5]
for name, k in (('March', 0), ('Stand', 1), ('Sentry', 0)):     # the hand closed about the strap
    for p in MOVES[name][k].poses:
        p.open = [0.35, -0.2]


# ---- With a pistol ----
def pistol_pose(p, reach, yaw=0.0, lift=0.0):
    """The pistol in the right hand, the arm out ahead."""
    c, r = chest_point(p, SHOULDER * V(1, -1, 1))
    d = rot(yaw) @ unit(V(1, 0.14, lift))
    p.weapon, p.weaponr, p.weapon_on = c + d * reach, about(yaw, math.degrees(math.asin(lift / math.sqrt(1.02 + lift * lift)))), -1
    p.hold = [None, RIGHT_GRIP]
    p.elbow[1] = V(-0.2, -0.8, -1)


a = advancing(lean=14)
for i, p in enumerate(a):                       # an officer goes ahead, pistol in hand, looks back and waves his men on
    t = i / N
    pistol_pose(p, 0.36, -8, -0.55)
    p.head = V(10 * S(t), 2, 0)
arms(a, (0,), 24)
add('AdvancePistol', a, 1.05, 1.55)


@move('FirePistol', 2.4)
def _(t):                                       # standing sideways, two shots
    p = Pose()
    plant(p, 1, 0.16, -0.10, yaw=8), plant(p, 0, -0.16, 0.12, yaw=62)
    k = kick(t, 0.20, 0.05) + kick(t, 0.62, 0.05)
    p.hips, p.hipr, p.spine = V(0, 0, 0.935), rot(38, 1), V(6, 2 - 2 * k, 0)
    p.head = V(-2, 2, 4)
    pistol_pose(p, 0.545 - 0.02 * k, 0.6 * S(t), 0.02 + 0.12 * k)
    p.hand[0] = (V(-0.14, 0.17, 1.0), V(-0.5, -0.6, -0.5), V(-0.2, 0.2, 0.9))
    p.elbow[0] = V(-0.6, 1, -0.1)
    return p


# ---- Guns lower and higher than the usual ----  breeches and hand wheels as a-guns measured them on its models, metres above the ground:
# LoadLow and ServeLow: 0.66 to 0.76 and 0.59 to 0.78 (Pak 36, Bofors 37, 45 mm, light infantry gun); Load and Serve: about 1.0 and 0.78; LoadHigh and ServeHigh: 1.24 to 1.28 and
# 0.98 to 1.24 (105 mm and 150 mm howitzers; on the mounts of the heavy anti-aircraft guns and the 21 cm mortar, whose crews stand on them).
@move('LoadLow', 3.2)
def _(t):                                       # on a knee, takes a round from the ground at his right and pushes it into the breech at 0.70 m
    p = kneeling(10)
    k = float(smooth(0.12, 0.38, t) * smooth(0.82, 0.62, t))
    push = float(smooth(0.36, 0.46, t) * smooth(0.60, 0.50, t))
    p.hips, p.hipr = V(-0.13 + 0.05 * push, 0, 0.42), rot(-40 + 26 * k, 6 + 6 * k)
    p.spine = V(-14 * (1 - k), 22 - 4 * k + 10 * push, 0)
    p.head = V(-46 * (1 - k), 20 - 6 * k, 0)
    yaw = -48 * (1 - k)
    d = rot(yaw) @ V(1, 0, 0)
    c = d * (0.40 + 0.18 * k + 0.14 * push) + V(0, 0, 0.30 * (1 - k) + 0.70 * k)
    l = rot(yaw) @ V(0, 1, 0)
    p.prop, p.propr = c, rot(yaw)
    p.hand = [(c - d * 0.10 + l * 0.085, d * 0.85 - l * 0.35 - V(0, 0, 0.2), V(0, 0, 1) + d * 0.2), (c - d * 0.22 - l * 0.075, d * 0.9 + l * 0.3, V(0, 0, 1) - l * 0.2)]
    p.elbow = [V(-0.3, 1, -0.5), V(-0.4, -1, -0.3)]
    p.open = [0.15, 0.15]
    sling(p, 1)
    return p


def lifting(t, high):
    """Standing, lifts a heavy round from the side to a breech so high and rams it home."""
    p = Pose()
    k = shell_cycle(t)
    low = float(smooth(0.82, 1.0, t) + smooth(0.18, 0.0, t))
    push = float(smooth(0.42, 0.52, t) * smooth(0.64, 0.54, t))
    yaw = -50 * (1 - k)
    plant(p, 0, 0.22 + 0.04 * k, 0.15, yaw=0), plant(p, 1, -0.18, -0.19, yaw=-32)
    p.hips, p.hipr = V(0.02 + 0.10 * push, -0.04, 0.905 - 0.13 * low), rot(yaw * 0.5, 3 + 14 * low + 5 * push)
    p.spine = V(yaw * 0.5, 4 + 24 * low - (4 + 22 * (high - 1.26)) * k + 7 * push, 0)
    p.head = V(yaw, 4 + 16 * low - 30 * (high - 1.26) * k, 0)
    p.knee = [V(1, 0.25, 0), V(1, -0.45, 0)]
    d, l = rot(yaw) @ V(1, 0, 0), rot(yaw) @ V(0, 1, 0)
    c = d * (0.36 + 0.10 * k + 0.17 * push) + V(0, 0, high * k + (0.98 - 0.36 * low) * (1 - k))
    p.prop, p.propr = c, rot(yaw)
    p.hand = [(c - d * 0.04 + l * 0.085 - V(0, 0, 0.02), d * 0.75 - l * 0.35 - V(0, 0, 0.25), V(0, 0, 1) + d * 0.3), (c - d * 0.17 - l * 0.085, d * 0.85 + l * 0.3, V(0, 0, 1) - l * 0.2)]
    p.elbow = [V(-0.3, 0.8, -1), V(-0.5, -0.9, -0.6)]
    p.open = [0.15, 0.15]
    sling(p, 1)
    return p


@move('LoadHigh', 4.4)
def _(t):
    return lifting(t, 1.26)


@move('LoadUp', 4.6)
def _(t):                                       # from the ground up to the breech of an 88 mm, 76 mm or 75 mm anti-aircraft gun: 1.42 to 1.62 m
    return lifting(t, 1.52)


@move('ServeLow', 3.0)
def _(t):                                       # low behind the sight of a small gun, the wheels at 0.62 and 0.74 m
    p = kneeling(24)
    p.hips, p.hipr, p.spine = V(-0.15, 0, 0.385), rot(-12, 10), V(0, 26 + S(t), 0)
    a = TAU * t
    p.hand = [(V(0.33 + 0.04 * math.cos(a), 0.14, 0.62 + 0.04 * math.sin(a)), V(0.9, 0, -0.2), V(0, -0.4, 1)), (V(0.32, -0.12 + 0.02 * math.cos(2 * a), 0.74 + 0.02 * math.sin(2 * a)), V(0.9, 0.1, -0.1), V(0, 0.4, 1))]
    p.elbow = [V(-0.3, 1, -0.4), V(-0.3, -1, -0.4)]
    p.head = V(0, 4, 5)
    p.open = [0.0, 0.0]
    sling(p, 1)
    return p


@move('ServeHigh', 3.4)
def _(t):                                       # standing at the sight, the wheels at 1.00 and 1.14 m
    p = Pose()
    plant(p, 0, 0.12, 0.15, yaw=4), plant(p, 1, -0.14, -0.15, yaw=-24)
    p.hips, p.hipr, p.spine = V(-0.01, 0, 0.925), rot(-8, 5), V(4, 14 + S(t), 0)
    a = TAU * t
    p.hand = [(V(0.38 + 0.05 * math.cos(a), 0.15, 1.00 + 0.05 * math.sin(a)), V(0.9, 0, 0.0), V(0, -0.4, 1)), (V(0.37, -0.14 + 0.02 * math.cos(2 * a), 1.14 + 0.02 * math.sin(2 * a)), V(0.9, 0.1, 0.1), V(0, 0.4, 1))]
    p.elbow = [V(-0.3, 1, -0.8), V(-0.3, -1, -0.8)]
    p.head = V(0, 5, 5)
    p.open = [0.0, 0.0]
    sling(p, 1)
    return p


import fight                                    # noqa: E402  more movements, built on these
import life                                     # noqa: E402
import work                                     # noqa: E402
import crews                                    # noqa: E402
import village                                  # noqa: E402


# ---- The cheek on the stock ----
EYE = V(0.098, -0.030, 1.655)                   # the right eye
def cheek(p):
    """Who aims looks along the barrel: the rifle a little higher and nearer the neck, the head bent over it until the eye stands behind the sight."""
    r, at = solve(p)
    w = r[WEAPON]
    e = w.T @ (at[HEAD] + r[HEAD] @ (EYE - JOINT[HEAD]) - at[WEAPON])
    much = float(smooth(0.95, 0.975, (w.T @ r[HEAD])[0, 0]) * smooth(0.27, 0.21, np.linalg.norm(e - V(-0.12, 0, 0.07))))
    if much < 0.02 or p.weapon_on >= 0:
        return
    neck = w.T @ (at[HEAD] - at[WEAPON])
    go = (neck - V(-0.212, 0.080, -0.010)) * V(0.7, 1, 1)
    go *= min(1.0, 0.095 / (np.linalg.norm(go) + 1e-9)) * much
    p.weapon = p.weapon + w @ go
    p.shrug[1] = p.shrug[1] + V(0.018, 0.010, 0.030) * much
    r, at = solve(p)
    to = at[WEAPON] + w @ V(-0.080, 0.004, 0.083) - at[HEAD]
    first = w @ rot(0, 4, 14)
    a, b_ = unit(first @ (EYE - JOINT[HEAD])), unit(to)
    c = np.cross(a, b_)
    want = fromvec(unit(c) * math.atan2(np.linalg.norm(c), a @ b_)) @ first if np.linalg.norm(c) > 1e-6 else first
    p.headr = slerp(r[HEAD], want, much)


for name in ('Prone', 'Kneel', 'FireProne', 'FireKneel', 'FireStand'):
    for m in MOVES[name]:
        for p in {id(p): p for p in m.poses}.values():
            cheek(p)
        m.solved = None
