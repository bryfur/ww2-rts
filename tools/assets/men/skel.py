"""The skeleton of all men, and how a pose is solved: feet and hands are put where they belong, knees and elbows follow.

Built standing at ease with the arms 35 degrees out. A man of 1.75 m, 1.78 in boots. Lengths of limbs as shares of the height
after the usual tables (Winter: thigh 0.245, shin 0.246, upper arm 0.186, forearm 0.146), rounded."""
import math
import numpy as np
from kit import V, unit, smooth, TAU

BONES = ['hips', 'spine', 'chest', 'head', 'clavicle.L', 'upper_arm.L', 'forearm.L', 'hand.L', 'clavicle.R', 'upper_arm.R', 'forearm.R', 'hand.R',
         'thigh.L', 'shin.L', 'foot.L', 'thigh.R', 'shin.R', 'foot.R', 'weapon', 'prop',
         'toes.L', 'toes.R', 'fingers.L', 'fingers.R', 'strap.a', 'strap.b', 'strap.c', 'leg.L', 'leg.R']          # the last two: a machine gun's bipod
PARENT = [-1, 0, 1, 2, 2, 4, 5, 6, 2, 8, 9, 10, 0, 12, 13, 0, 15, 16, -1, -1, 14, 17, 7, 11, -1, -1, -1, -1, -1]
HIPS, SPINE, CHEST, HEAD, CLAV, UPPER, FORE, HAND, THIGH, SHIN, FOOT, WEAPON, PROP, TOES, FINGERS, STRAP, BILEG = 0, 1, 2, 3, 4, 5, 6, 7, 12, 13, 14, 18, 19, 20, 22, 24, 27
NB = len(BONES)
ARM, LEG = (0, 4), (0, 3)                       # what to add for the right side

OUT = math.radians(35)
UPPER_L, FORE_L, THIGH_L, SHIN_L = 0.290, 0.262, 0.440, 0.415
ARM_DIR = V(0.0, math.sin(OUT), -math.cos(OUT))
SHOULDER = V(-0.012, 0.180, 1.405)
ELBOW = SHOULDER + ARM_DIR * UPPER_L
WRIST = ELBOW + ARM_DIR * FORE_L
HIP = V(0.0, 0.092, 0.945)
KNEE = V(0.0, 0.092, 0.505)
ANKLE = V(0.0, 0.092, 0.090)
GRIP, CURL = 0.084, 0.028                      # from the wrist to the middle of the fist: along the hand, out of the palm
SPLAY = math.degrees(math.atan2(0.12, 0.31))    # a standing bipod's legs stand out so far, each
BIPOD = V(0.70, 0, 0.060)                      # where the legs of a bipod are fastened, from the grip
SOLE = V(0.0, 0.0, -0.090)                      # from the ankle to the sole under it
HEEL, BALL, TOE = -0.070, 0.120, 0.198          # along the sole from there
MIR = V(1, -1, 1)

JOINT = np.zeros((NB, 3))
STRAP_AT = (V(-0.03, 0.027, -0.034), V(0.08, 0.028, -0.036), V(0.20, 0.028, -0.034))      # the three places of the strap that can leave the weapon, from the grip
JOINT[HIPS], JOINT[SPINE], JOINT[CHEST], JOINT[HEAD] = V(0, 0, 0.975), V(-0.005, 0, 1.075), V(-0.012, 0, 1.225), V(-0.002, 0, 1.530)
JOINT[CLAV], JOINT[UPPER], JOINT[FORE], JOINT[HAND] = V(0.0, 0.025, 1.425), SHOULDER, ELBOW, WRIST
JOINT[THIGH], JOINT[SHIN], JOINT[FOOT] = HIP, KNEE, ANKLE
JOINT[WEAPON], JOINT[PROP] = V(0.28, 0, 1.02), V(0.28, 0, 0.82)       # built lying before the body, so that a man at rest has his true size
for k in range(4):
    JOINT[CLAV + 4 + k] = JOINT[CLAV + k] * MIR
for k in range(3):
    JOINT[THIGH + 3 + k] = JOINT[THIGH + k] * MIR
for k in (0, 1):
    g = V(1, 1 - 2 * k, 1)
    JOINT[TOES + k] = (ANKLE + SOLE + V(BALL, 0, 0.022)) * g
    JOINT[FINGERS + k] = (WRIST + ARM_DIR * 0.080) * g
    JOINT[BILEG + k] = JOINT[WEAPON] + BIPOD
for k in range(3):
    JOINT[STRAP + k] = JOINT[WEAPON] + STRAP_AT[k]


def rot(yaw=0.0, pitch=0.0, roll=0.0):
    """Degrees. Yaw turns left, pitch leans forward (nose down), roll tips to the right."""
    y, p, r = np.radians([yaw, pitch, roll])
    cy, sy, cp, sp, cr, sr = math.cos(y), math.sin(y), math.cos(p), math.sin(p), math.cos(r), math.sin(r)
    return np.array([[cy, -sy, 0], [sy, cy, 0], [0, 0, 1]]) @ np.array([[cp, 0, sp], [0, 1, 0], [-sp, 0, cp]]) @ np.array([[1, 0, 0], [0, cr, -sr], [0, sr, cr]])


def frame(x, near):
    """Columns: x, then as near to `near` as it goes, then the third."""
    x = unit(x)
    y = near - x * (near @ x)
    if np.linalg.norm(y) < 1e-4:
        y = V(0, 0, 1) - x * x[2] if abs(x[2]) < 0.9 else V(1, 0, 0) - x * x[0]
    y = unit(y)
    return np.stack([x, y, np.cross(x, y)], 1)


def rotvec(r):
    c = np.clip((np.trace(r) - 1) / 2, -1, 1)
    a = math.acos(c)
    if a < 1e-6:
        return V(0, 0, 0)
    if a > math.pi - 1e-3:
        w = np.linalg.eigh((r + r.T) / 2)[1][:, 2]
        return w * a
    return V(r[2, 1] - r[1, 2], r[0, 2] - r[2, 0], r[1, 0] - r[0, 1]) * a / (2 * math.sin(a))


def fromvec(v):
    a = np.linalg.norm(v)
    if a < 1e-9:
        return np.eye(3)
    k = v / a
    K = np.array([[0, -k[2], k[1]], [k[2], 0, -k[0]], [-k[1], k[0], 0]])
    return np.eye(3) + math.sin(a) * K + (1 - math.cos(a)) * K @ K


def slerp(a, b, t):
    return a @ fromvec(rotvec(a.T @ b) * t)


class Pose:
    """Everything a pose is made of. Hands: either `hand[s]` = (wrist, direction of the fingers or None, thumb), or `hold[s]` = a grip on the weapon
    (or, if `onprop[s]`, on the thing in `prop`) given as (middle of the fist, thumb, palm) in its own space."""
    def __init__(self):
        self.hips, self.hipr = V(0, 0, 0.965), np.eye(3)
        self.spine = V(0, 0, 0)                 # yaw, pitch, roll of the chest against the hips
        self.head = V(0, 0, 0)                  # yaw, pitch, roll against the ground, turned by `heading`
        self.heading = 0.0                      # which way the body faces, degrees; for those who lie or sit sideways
        self.headr = None                       # or the whole turn of the head
        self.foot = [V(0, 0.10, 0), V(0, -0.10, 0)]             # the sole under the ankle
        self.footr = [V(8, 0, 0), V(-8, 0, 0)]                  # yaw, pitch (toes down), roll
        self.toe = [0.0, 0.0]                   # how far the toes are bent up against the foot, degrees
        self.open = [0.35, 0.35]                # the hands: 1 flat, 0 closed about something, below that a fist; a hand on a grip is closed by itself
        self.strap = None                       # where the strap runs when the weapon hangs: three places on the resting chest
        self.strapfix = None
        self.footm = [None, None]               # or the whole turn of the foot
        self.knee = [V(1, 0.12, 0), V(1, -0.12, 0)]
        self.hand = [(V(0.03, 0.25, 0.90), None, V(1, 0, 0)), (V(0.03, -0.25, 0.90), None, V(1, 0, 0))]
        self.hold = [None, None]
        self.onprop = [False, False]
        self.fixed = [None, None]               # or (wrist, turn of the hand), as solved before: used while mixing
        self.elbow = [V(-0.8, 0.45, -0.5), V(-0.8, -0.45, -0.5)]
        self.shrug = [V(0, 0, 0), V(0, 0, 0)]   # moves the shoulders: forward, out, up
        self.weapon, self.weaponr, self.weapon_on = V(0.2, 0, 1.0), np.eye(3), -1       # -1: in the man's space, else in the space of that bone's rest
        self.prop, self.propr, self.prop_on = None, np.eye(3), -1       # None: the bipod of a machine gun, which hangs on the weapon
        self.bipod = 0.0                        # 0 folded back under the barrel, 1 standing

    def copy(self):
        import copy
        return copy.deepcopy(self)


def mix(a, b, t):
    """From pose a to pose b. Grips that are the same in both are kept; otherwise hands and weapon go from where they are in one to where they are in the other."""
    if t <= 0 or a is b:
        return a
    if t >= 1:
        return b
    p = a.copy()
    lerp = lambda x, y: x * (1 - t) + y * t
    for k in ('hips', 'spine', 'head', 'heading'):
        setattr(p, k, lerp(getattr(a, k), getattr(b, k)))
    p.toe, p.open = [lerp(a.toe[s], b.toe[s]) for s in (0, 1)], [lerp(0.0 if a.hold[s] is not None else a.open[s], 0.0 if b.hold[s] is not None else b.open[s]) for s in (0, 1)]
    p.hipr, p.bipod = slerp(a.hipr, b.hipr, t), lerp(a.bipod, b.bipod)
    (ra, pa), (rb, pb) = solve(a), solve(b)
    if a.headr is not None or b.headr is not None:
        p.headr = slerp(ra[HEAD], rb[HEAD], t)
    for s in (0, 1):
        for k in ('foot', 'footr', 'knee', 'elbow', 'shrug'):
            getattr(p, k)[s] = lerp(getattr(a, k)[s], getattr(b, k)[s])
        if a.footm[s] is not None or b.footm[s] is not None:
            p.footm[s] = slerp(ra[FOOT + LEG[s]], rb[FOOT + LEG[s]], t)
        h = HAND + ARM[s]
        same = a.hold[s] is not None and b.hold[s] is not None and a.onprop[s] == b.onprop[s] and np.allclose(np.array(a.hold[s], float), np.array(b.hold[s], float))
        if not same:
            p.hold[s], p.fixed[s] = None, (lerp(pa[h], pb[h]), slerp(ra[h], rb[h], t))
    p.weapon, p.weaponr, p.weapon_on = lerp(pa[WEAPON], pb[WEAPON]), slerp(ra[WEAPON], rb[WEAPON], t), -1
    if a.strap is not None or b.strap is not None or a.strapfix is not None or b.strapfix is not None:
        p.strapfix = [(lerp(pa[STRAP + s], pb[STRAP + s]), slerp(ra[STRAP + s], rb[STRAP + s], t)) for s in range(3)]
    if a.prop is not None or b.prop is not None:
        p.prop, p.propr, p.prop_on = lerp(pa[PROP], pb[PROP]), slerp(ra[PROP], rb[PROP], t), -1
    return p


def about(yaw, pitch=0.0, roll=0.0):
    """The frame of a weapon that points that way: pitch up is positive here."""
    return rot(yaw, -pitch, roll)


def solve(p, warn=None):
    """The turn and the place of every bone: r[20,3,3], at[20,3] (where its joint is)."""
    r, at = np.zeros((NB, 3, 3)), np.zeros((NB, 3))
    r[:] = np.eye(3)
    r[HIPS], at[HIPS] = p.hipr, p.hips
    child = lambda b, of: at[of] + r[of] @ (JOINT[b] - JOINT[of])
    y, pi, ro = p.spine
    r[SPINE], at[SPINE] = r[HIPS] @ rot(y * 0.4, pi * 0.5, ro * 0.5), child(SPINE, HIPS)
    at[CHEST] = child(CHEST, SPINE)
    r[CHEST] = r[HIPS] @ rot(y, pi, ro)
    at[HEAD] = child(HEAD, CHEST)
    r[HEAD] = p.headr if p.headr is not None else rot(p.heading) @ rot(*p.head)
    place = lambda pos, turn, on: (pos, turn) if on < 0 else (at[on] + r[on] @ (pos - JOINT[on]), r[on] @ turn)
    at[WEAPON], r[WEAPON] = place(p.weapon, p.weaponr, p.weapon_on)
    if p.prop is None:
        r[PROP], at[PROP] = r[WEAPON], at[WEAPON] + r[WEAPON] @ BIPOD
    elif p.prop_on < HAND:
        at[PROP], r[PROP] = place(p.prop, p.propr, p.prop_on)
    for s in (0, 1):                            # the bipod, folded back or standing; the strap, on the weapon or round the man
        g = 1 - 2 * s
        close = 1 - p.bipod
        r[BILEG + s] = r[WEAPON] @ rot(0, 84 * close) @ rot(roll=-g * SPLAY * close)
        at[BILEG + s] = at[WEAPON] + r[WEAPON] @ BIPOD
    for s in range(3):
        if p.strapfix is not None:
            at[STRAP + s], r[STRAP + s] = p.strapfix[s]
        elif p.strap is None:
            at[STRAP + s], r[STRAP + s] = at[WEAPON] + r[WEAPON] @ STRAP_AT[s], r[WEAPON]
        else:
            at[STRAP + s] = at[CHEST] + r[CHEST] @ (p.strap[s] - JOINT[CHEST])
            r[STRAP + s] = r[CHEST] @ np.stack([V(0, 0, 1), V(1, 0, 0), V(0, 1, 0)], 1)
    for s in (0, 1):
        k, sign = ARM[s], 1 - 2 * s
        c, u, f, h = CLAV + k, UPPER + k, FORE + k, HAND + k
        mir = V(1, sign, 1)
        if p.hold[s] is not None:
            on = PROP if p.onprop[s] else WEAPON
            fist, thumb, palm = (np.asarray(q, float) for q in p.hold[s])
            fist, thumb, palm = at[on] + r[on] @ fist, r[on] @ unit(thumb), r[on] @ unit(palm)
            fingers = unit(np.cross(thumb, palm)) * sign
            wrist = fist - fingers * GRIP - palm * CURL
        elif p.fixed[s] is not None:
            wrist, fingers, thumb = p.fixed[s][0], None, None
        else:
            wrist, fingers, thumb = p.hand[s]
        # The shoulder gives way towards the hand.
        at[c] = child(c, CHEST)
        rest = at[CHEST] + r[CHEST] @ (JOINT[u] - JOINT[CHEST])
        want = r[CHEST].T @ (wrist - rest) / (UPPER_L + FORE_L)
        shift = V(0.040 * np.clip(want[0], -0.6, 1), 0.02 * sign * np.clip(want[1] * sign, -1, 1), 0.065 * float(smooth(-0.35, 1.0, want[2]))) + p.shrug[s] * mir
        arm = JOINT[u] - JOINT[c]
        moved = unit(arm + shift) * np.linalg.norm(arm)
        r[c] = r[CHEST] @ frame(moved, V(1, 0, 0)) @ frame(arm, V(1, 0, 0)).T
        at[u] = at[c] + r[c] @ arm
        far = np.linalg.norm(wrist - at[u]) - (UPPER_L + FORE_L) * 0.9985
        if far > 0:                             # out of reach: the left hand slides back along the weapon, then the shoulder goes with the arm a little farther
            if s == 0 and p.hold[0] is not None and not p.onprop[0]:
                x = r[WEAPON] @ V(1, 0, 0)
                along = (wrist - at[u]) @ x
                gone = wrist - at[u] - x * along                        # the least distance left if he slid all the way
                room = (UPPER_L + FORE_L) ** 2 * 0.997 - gone @ gone
                wrist = wrist - x * np.clip(abs(along) - math.sqrt(max(0.0, room)), 0, 0.12) * np.sign(along)
                far = max(0.0, np.linalg.norm(wrist - at[u]) - (UPPER_L + FORE_L) * 0.9985)
            moved = unit(moved + r[CHEST].T @ unit(wrist - at[u]) * min(1.35 * far, 0.055)) * np.linalg.norm(arm)
            r[c] = r[CHEST] @ frame(moved, V(1, 0, 0)) @ frame(arm, V(1, 0, 0)).T
            at[u] = at[c] + r[c] @ arm
        a, b, lack = limb(at[u], wrist, UPPER_L, FORE_L, p.elbow[s])
        if warn is not None and lack > 0.012:
            warn.append(f'arm {"LR"[s]} short by {lack * 100:.1f} cm')
        d0 = ARM_DIR * mir
        pole = p.elbow[s]
        r[u] = frame(a - at[u], pole) @ frame(d0, V(-1, 0, 0)).T
        at[f], at[h] = a, b
        r[f] = frame(b - a, -(at[u] + b - 2 * a) if np.linalg.norm(np.cross(unit(a - at[u]), unit(b - a))) > 0.03 else pole) @ frame(d0, V(-1, 0, 0)).T
        if p.fixed[s] is not None and p.hold[s] is None:
            r[h] = p.fixed[s][1]
        else:
            r[h] = frame(unit(b - a) if fingers is None else fingers, thumb) @ frame(d0, V(1, 0, 0)).T
        wide = 0.0 if p.hold[s] is not None else p.open[s]
        at[FINGERS + s], r[FINGERS + s] = child(FINGERS + s, h), r[h] @ fromvec(V(math.radians(72 * wide) * sign, 0, 0))
        k = LEG[s]
        t, sh, fo = THIGH + k, SHIN + k, FOOT + k
        at[t] = child(t, HIPS)
        r[fo] = p.footm[s] if p.footm[s] is not None else rot(p.heading) @ rot(*p.footr[s])
        ankle = p.foot[s] - r[fo] @ SOLE
        a, b, lack = limb(at[t], ankle, THIGH_L, SHIN_L, p.knee[s])
        if warn is not None and lack > 0.012:
            warn.append(f'leg {"LR"[s]} short by {lack * 100:.1f} cm')
        d0 = V(0, 0, -1)
        bent = np.linalg.norm(np.cross(unit(a - at[t]), unit(b - a))) > 0.03
        pole = 2 * a - at[t] - b if bent else p.knee[s]
        r[t], r[sh] = frame(a - at[t], pole) @ frame(d0, V(1, 0, 0)).T, frame(b - a, pole) @ frame(d0, V(1, 0, 0)).T
        at[sh], at[fo] = a, b
        at[TOES + s], r[TOES + s] = child(TOES + s, fo), r[fo] @ rot(0, -p.toe[s])
    if p.prop is not None and p.prop_on >= HAND:
        at[PROP], r[PROP] = place(p.prop, p.propr, p.prop_on)
    return r, at


def limb(a, b, l1, l2, pole):
    d = b - a
    want = np.linalg.norm(d)
    l = np.clip(want, abs(l1 - l2) + 0.02, (l1 + l2) * 0.9985)
    d = unit(d)
    k = (l1 * l1 + l * l - l2 * l2) / (2 * l)
    side = pole - d * (pole @ d)
    if np.linalg.norm(side) < 1e-5:
        side = V(0, 0, 1) - d * d[2]
    return a + d * k + unit(side) * math.sqrt(max(0, l1 * l1 - k * k)), a + d * l, max(0.0, want - l)


def matrices(r, at):
    """From the place in the rest pose to the place now: for every bone three rows of four."""
    return np.concatenate([r, (at - np.einsum('bij,bj->bi', r, JOINT))[..., None]], 2)


# ---- The same skeleton in Blender ----
TAILS = {HIPS: V(0, 0, 0.1), SPINE: V(0, 0, 0.15), CHEST: V(0, 0, 0.28), HEAD: V(0, 0, 0.22), WEAPON: V(0.2, 0, 0), PROP: V(0.1, 0, 0), TOES: V(0.07, 0, 0), TOES + 1: V(0.07, 0, 0), FINGERS: V(0, 0, -0.08), FINGERS + 1: V(0, 0, -0.08),
         STRAP: V(0.05, 0, 0), STRAP + 1: V(0.05, 0, 0), STRAP + 2: V(0.05, 0, 0), BILEG: V(0, 0, -0.3), BILEG + 1: V(0, 0, -0.3)}


def armature(name='Man', bones=BONES, parent=PARENT, joint=JOINT, tails=None):
    import bpy
    from mathutils import Vector
    if tails is None:
        tails = dict(TAILS)
        for k, d, l in ((CLAV, SHOULDER - JOINT[CLAV], 1), (UPPER, ARM_DIR, UPPER_L), (FORE, ARM_DIR, FORE_L), (HAND, ARM_DIR, 0.12), (THIGH, V(0, 0, -1), THIGH_L), (SHIN, V(0, 0, -1), SHIN_L), (FOOT, V(1, 0, -0.2), 0.16)):
            tails[k], tails[k + (4 if k < THIGH else 3)] = d * l, d * l * MIR
    arm = bpy.data.armatures.new(name)
    ob = bpy.data.objects.new(name, arm)
    bpy.context.scene.collection.objects.link(ob)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.mode_set(mode='EDIT')
    eb = []
    for i, b in enumerate(bones):
        e = arm.edit_bones.new(b)
        e.head, e.tail = Vector(joint[i]), Vector(joint[i] + tails[i])
        eb.append(e)
    for i, q in enumerate(parent):
        if q >= 0:
            eb[i].parent = eb[q]
    bpy.ops.object.mode_set(mode='OBJECT')
    for b in ob.pose.bones:
        b.rotation_mode = 'QUATERNION'
    return ob


def action(ob, name, frames, props, bones=BONES, parent=PARENT, joint=JOINT, loop=True):
    """frames: list of (r, at) as solve() gives them. One Blender frame each; a loop gets its first again at the end."""
    import bpy
    from mathutils import Matrix
    from bpy_extras import anim_utils
    rest = [np.array(ob.data.bones[b].matrix_local) for b in bones]
    act = bpy.data.actions.new(name)
    act.use_fake_user = True
    slot = act.slots.new(id_type='OBJECT', name=ob.name)
    bag = anim_utils.action_ensure_channelbag_for_slot(act, slot)
    seq = list(frames) + ([frames[0]] if loop else [])
    n = len(seq)
    M = np.zeros((n, len(bones), 4, 4))
    for i, (r, at) in enumerate(seq):
        for b in range(len(bones)):
            m = np.eye(4)
            m[:3, :3], m[:3, 3] = r[b], at[b] - r[b] @ joint[b]
            M[i, b] = m @ rest[b]
    for b, bone in enumerate(bones):
        last, loc, qua = None, np.zeros((n, 3)), np.zeros((n, 4))
        for i in range(n):
            q = parent[b]
            local = np.linalg.inv(rest[b]) @ M[i, b] if q < 0 else np.linalg.inv(np.linalg.inv(rest[q]) @ rest[b]) @ np.linalg.inv(M[i, q]) @ M[i, b]
            l, qt, _ = Matrix(local.tolist()).decompose()
            if last is not None and last.dot(qt) < 0:
                qt.negate()
            last = qt
            loc[i], qua[i] = l, qt
        for path_, data in (('location', loc), ('rotation_quaternion', qua)):
            for c in range(data.shape[1]):
                fc = bag.fcurves.new(f'pose.bones["{bone}"].{path_}', index=c, group_name=bone)
                fc.keyframe_points.add(n)
                co = np.stack([np.arange(n, dtype=float), data[:, c]], 1).astype(np.float32)
                fc.keyframe_points.foreach_set('co', co.ravel())
                fc.keyframe_points.foreach_set('interpolation', np.ones(n, int))        # straight lines
                fc.update()
    act.frame_start, act.frame_end, act.use_frame_range = 0, n - 1, True
    act.use_cyclic = loop
    for k, v in props.items():
        act[k] = v
    act['loop'] = int(loop)
    return act


def play(ob, act):
    ob.animation_data_create()
    ob.animation_data.action = act
    ob.animation_data.action_slot = act.slots[0]
