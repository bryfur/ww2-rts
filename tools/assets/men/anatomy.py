"""The body under the clothes: the base mesh of MakeHuman (CC0, base/take.py), moulded to a man and brought onto our skeleton.

    m = Man(muscle=0.5, weight=0.4, faces={...})      a body in the pose everything is built in: standing, the arms 35 degrees out, hands half closed
    m.p, m.w      places (metres) and how much each of our bones holds them
    m.group('body')   the faces of one part of the base mesh; besides the body there is a suit `helper-tights` a finger wide of it, which clothes are cut from"""
import json, os
import numpy as np
from kit import V, unit, smooth
import skel
from skel import *

B = np.load(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'base', 'body.npz'))
BASE, FACES, FUV, UV, GROUP, GROUPS = B['v'].astype(float), B['f'].astype(int), B['fuv'].astype(int), B['uv'].astype(float), B['group'], [str(g) for g in B['groups']]
RIG = json.loads(str(B['joints']))
MH = [str(b) for b in B['bones']]
SHAPES = {str(n): i for i, n in enumerate(B['names'])}
N = len(BASE)


def shape(name, much=1.0, out=None):
    out = np.zeros((N, 3)) if out is None else out
    if name.endswith('averagemuscle-averageweight') and name not in SHAPES:
        return out                              # the base mesh itself
    i = SHAPES[name]
    a, b = B['first'][i], B['first'][i + 1]
    out[B['at'][a:b]] += B['d'][a:b] * (1e-5 * much)
    return out


def macro(sex, people, age, muscle, weight, out, proportions=0.4):
    """people: {'caucasian': 1}; age 0 (young) to 1 (old); muscle and weight 0 to 1, 0.5 is average."""
    low = lambda t: {'min': max(0.0, 1 - 2 * t), 'average': 1 - abs(2 * t - 1), 'max': max(0.0, 2 * t - 1)}
    if sex == 'female' or age < 0:
        muscle = 0.5                            # the base has no others of them
    for a, ka in (('young', 1 - age), ('old', age)) if age >= 0 else (('child', 1.0),):         # below 0: a child of some ten years
        if ka <= 0:
            continue
        for q, kq in people.items():
            shape(f'macrodetails/{q}-{sex}-{a}', ka * kq, out)
        for m, km in low(muscle).items():
            for w, kw in low(weight).items():
                if km * kw > 0:
                    shape(f'macrodetails/universal-{sex}-{a}-{m}muscle-{w}weight', ka * km * kw, out)
        if a != 'child':
            shape(f'macrodetails/proportions/{sex}-{a}-averagemuscle-averageweight-idealproportions', ka * proportions, out)
    return out


# Which of our bones a bone of the base mesh goes with
def ours(b):
    side = {'.L': 0, '.R': 1}.get(b[-2:], 0)
    n = b[:-2] if b[-2:] in ('.L', '.R') else b
    for start, k in (('upperleg', THIGH + LEG[side]), ('lowerleg', SHIN + LEG[side]), ('foot', FOOT + LEG[side]), ('toe', TOES + side), ('clavicle', CLAV + ARM[side]), ('shoulder', CLAV + ARM[side]), ('upperarm', UPPER + ARM[side]),
                     ('lowerarm', FORE + ARM[side]), ('wrist', HAND + ARM[side]), ('metacarpal', HAND + ARM[side]), ('finger1', HAND + ARM[side]), ('finger', FINGERS + side), ('pelvis', HIPS), ('root', HIPS), ('spine05', HIPS), ('spine04', SPINE), ('spine03', SPINE),
                     ('spine', CHEST), ('breast', CHEST), ('neck01', CHEST)):
        if n.startswith(start):
            return k
    return HEAD


HOLD = np.zeros((N, len(MH)))
HOLD[B['hold_v'], B['hold_b']] = B['hold_w']
HOLD /= np.maximum(HOLD.sum(1, keepdims=True), 1e-9)
OURS = np.array([ours(b) for b in MH])


def turnto(a, b, near_a, near_b):
    """The turn that brings direction a to b, and near_a as near as it goes to near_b."""
    return frame(b, near_b) @ frame(a, near_a).T


class Man:
    def __init__(self, sex='male', people=None, age=0.12, muscle=0.47, weight=0.33, shapes=None, tall=1.75, curl=(66, 74, 48), lift=0.028, free=False):
        if free:                                # an empty hand: the fingers a little bent, the thumb beside them
            curl = (20, 30, 18)
        self.sex = sex
        d = np.zeros((N, 3))
        macro(sex, people or {'caucasian': 1.0}, age, muscle, weight, d)
        usual = BASE + d                        # his features change neither his height nor where his eyes are
        for k, much in {'neck/neck-scale-horiz-decr': 0.55, 'neck/neck-scale-depth-decr': 0.35, **(shapes or {})}.items():
            shape(k, much, d)
        p = BASE + d
        body = np.unique(FACES[GROUP == GROUPS.index('body')])
        s = tall / np.ptp(usual[body, 2])
        down = usual[body, 2].min() * s
        p, usual = p * s, usual * s
        p[:, 2] -= down
        usual[:, 2] -= down
        J = lambda b, e=0: p[RIG[b][e]].mean(0)
        self.raw = p.copy()
        M = {}                                  # for each bone of the base mesh: a matrix and a move
        put = lambda b, r, a, to: M.__setitem__(b, (r, to - r @ a))
        eye = np.eye(3)
        # The trunk: heights are brought to ours a piece at a time, by the way the joints lie.
        top, head = usual[body, 2].max(), usual[RIG['head'][0]].mean(0)[2]
        zs = [0, J('upperleg01.L')[2], J('upperarm01.L')[2], J('neck01')[2], head, top]
        zt = [lift, HIP[2], SHOULDER[2], lift + tall - (top - J('neck01')[2]) - 0.014, lift + tall - (top - head), lift + tall]
        x0, x1 = J('upperleg01.L')[0], J('upperarm01.L')[0] - SHOULDER[0]        # forward and back: hips and shoulders lie where our joints have them
        xz, xs = [zs[1], J('upperarm01.L')[2]], [x0, x1]
        lift_ = lambda a: np.stack([a[..., 0] - np.interp(a[..., 2], xz, xs), a[..., 1], np.interp(a[..., 2], zs, zt)], -1)
        q = lift_(p)
        self.about = dict(head=lift_(J('head')), eye=lift_(J('eye.L')), neck=lift_(J('neck01')), x0=x0, x1=x1, shoulder=lift_(J('upperarm01.L')))
        P = np.zeros((N, 3))
        done = np.zeros(N)

        def limb(bones, r, a, to, along=None, stretch=1.0, wide=1.0):
            """Vertices held by these bones, turned by r about a, brought to `to`, longer along `along` (before the turn)."""
            k = HOLD[:, [MH.index(b) for b in bones]].sum(1)
            on = k > 0
            v = (p[on] - a) * wide
            if along is not None:
                v = v + np.outer(v @ along, along) * (stretch / wide - 1)
            P[on] += (v @ r.T + to) * k[on, None]
            done[on] += k[on]

        for side, g in ((0, 1), (1, -1)):
            e = '.L' if side == 0 else '.R'
            mir = V(1, g, 1)
            sh, el, wr = J('upperarm01' + e), J('lowerarm01' + e), J('wrist' + e)
            k2, k5, k3 = J('finger2-1' + e), J('finger5-1' + e), J('finger3-1' + e)
            d0 = ARM_DIR * mir
            # The way elbow and hand are turned in the base mesh, brought to thumbs in front
            bend = unit(np.cross(unit(el - sh), unit(wr - el)))
            thumb = unit((k2 - k5) - unit(k3 - wr) * ((k2 - k5) @ unit(k3 - wr)))
            rh = turnto(k3 - wr, d0, thumb, V(1, 0, 0))
            fa = unit(wr - el)
            carried = rh.T @ V(1, 0, 0)         # what is in front at the hand, in the base mesh
            r2 = turnto(fa, d0, thumb, V(1, 0, 0))
            up = unit(el - sh)
            front = V(1, 0, 0)
            r0 = turnto(up, d0, front, V(1, 0, 0))
            r1 = slerp(r0, r2, 0.5)
            so, eo, wo = SHOULDER * mir, ELBOW * mir, WRIST * mir
            limb(['upperarm01' + e, 'upperarm02' + e], r0, sh, so, up, UPPER_L / np.linalg.norm(el - sh))
            st = FORE_L / np.linalg.norm(wr - el)
            limb(['lowerarm01' + e], r1, el, eo, fa, st)
            limb(['lowerarm02' + e], r2, wr, wo, fa, st)
            limb(['wrist' + e] + [f'metacarpal{i}' + e for i in (1, 2, 3, 4)], rh, wr, wo)
            to_hand = lambda a: rh @ (a - wr) + wo
            # The fingers close about something as thick as a rifle's neck
            axis = V(1, 0, 0)
            palm = np.cross(d0, V(1, 0, 0)) * g
            for f in (2, 3, 4, 5):
                r, at = fromvec(palm * g * np.radians({2: -7, 3: -1, 4: 6, 5: 13}[f])) @ rh, None        # side by side, not spread as in the base mesh
                for i in (1, 2, 3):
                    b = f'finger{f}-{i}' + e
                    a, z = J(b), J(b, 1)
                    at = to_hand(a) if at is None else at
                    extra = {2: 0.93, 3: 1.0, 4: 1.02, 5: 1.0}[f]
                    now = unit(r @ (z - a))
                    # Turned about the thumb's direction, from the back of the hand towards the palm
                    r = fromvec(axis * np.radians(-curl[i - 1] * extra) * g) @ r
                    limb([b], r, a, at)
                    at = at + r @ (z - a)
            r, at = rh, None
            for i, (bow, over, down) in ((1, (16, 26, 30)), (2, (16, 0, 14)), (3, (12, 0, 6))) if free else ((1, (16, 38, 34)), (2, (16, 16, 26)), (3, (12, 12, 20))):         # the thumb lies over them
                b = f'finger1-{i}' + e
                a, z = J(b), J(b, 1)
                at = to_hand(a) if at is None else at
                r = fromvec(d0 * np.radians(over) * -g) @ fromvec(palm * np.radians(down) * -g) @ fromvec(axis * np.radians(-bow * 0.8) * g) @ r
                limb([b], r, a, at)
                at = at + r @ (z - a)
            hi, kn, an = J('upperleg01' + e), J('lowerleg01' + e), J('foot' + e)
            ho, ko, ao = HIP * mir, KNEE * mir, ANKLE * mir
            a = unit(kn - hi)
            limb(['upperleg01' + e, 'upperleg02' + e], turnto(a, V(0, 0, -1), V(1, 0, 0), V(1, 0, 0)), hi, ho, a, THIGH_L / np.linalg.norm(kn - hi))
            a = unit(an - kn)
            limb(['lowerleg01' + e, 'lowerleg02' + e], turnto(a, V(0, 0, -1), V(1, 0, 0), V(1, 0, 0)), kn, ko, a, SHIN_L / np.linalg.norm(an - kn))
            toe = J('toe3-1' + e) - an
            toe[2] = 0
            rest = [b for b in MH if b.endswith(e) and (b.startswith('toe') or b.startswith('foot'))]
            limb(rest, turnto(unit(toe), V(1, 0, 0), V(0, 0, 1), V(0, 0, 1)), an, ao)
            # The shoulders: with the trunk, and drawn to where the arm begins
            k = HOLD[:, [MH.index(b + e) for b in ('clavicle', 'shoulder01')]].sum(1)
            on = k > 0
            far = np.clip((np.abs(p[on, 1]) - 0.03) / (abs(sh[1]) - 0.03), 0, 1)[:, None]
            P[on] += (q[on] + (so - lift_(sh)) * far) * k[on, None]
            done[on] += k[on]
        rest = 1 - done
        P += q * rest[:, None]
        self.p, self.lift = P, lift_
        self.w = np.zeros((N, NB))
        np.add.at(self.w.T, OURS, HOLD.T)
        self.joints = {b: J(b) for b in MH}

    @staticmethod
    def faces(*names):
        return np.isin(GROUP, [GROUPS.index(n) for n in names])
