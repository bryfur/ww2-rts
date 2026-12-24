"""Clothes cut from the suit of the base mesh and let fall in Blender: wool hangs, gathers over the belt and folds where the man bends.

    tools/assets/blender tools/assets/men/tailor.py -- [NAME...]        # sews them again, a few minutes each, into sewn/NAME.npz
A garment is a cage (the faces of the suit, a skirt hung on it) with its pattern on a flat sheet. Every face is parted in sixteen, the cloth is made a
little larger than the man, he bends elbows and knees to half of what he does in the field, it falls and comes to rest; then it is carried back
into the pose everything is built in, by the same two bones a vertex the game moves it with. So the folds lie right when he moves."""
import functools, math, os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
from kit import V, unit, smooth
from skel import *
import anatomy

FINE = 2                                        # how often each face is parted in four
SEWN = os.path.join(here, 'sewn')


def two(w):
    """The two bones that hold each place most, and the share of the first."""
    o = np.argsort(-w, 1)[:, :2]
    a, b = np.take_along_axis(w, o, 1).T
    b = np.where(b < 0.02, 0, b)
    o[b == 0, 1] = o[b == 0, 0]
    return o[:, 0], o[:, 1], a / (a + b)


def middle(k=1.0, legs=0.35):
    """The man half way to what he mostly does: elbows bent before him, knees a little."""
    p = Pose()
    rest_at = JOINT
    p.hips = V(-0.02, 0, 0.965 - 0.085 * k * legs)
    p.hipr = rot(pitch=6 * k * legs)
    p.spine = V(0, 8 * k, 0)
    for s in (0, 1):
        g = 1 - 2 * s
        p.foot[s] = V(0.02 * k * g, 0.11 * g, 0)
        d0 = ARM_DIR * V(1, g, 1)
        a = SHOULDER * V(1, g, 1)
        el = a + unit(d0 * (1 - k) + V(0.18, 0.34 * g, -0.92) * k) * UPPER_L
        w = el + unit(d0 * (1 - k) + V(0.72, -0.10 * g, -0.45) * k) * FORE_L
        p.hand[s] = (w, None, V(1, 0, 0) * (1 - k) + V(0.3, 0, 0.95) * k)
        p.elbow[s] = V(-0.6, 0.6 * g, -0.6)
    return solve(p)


def carry(p, w, rt, back=False):
    """Places moved with the bones, two to a place, as the game does it; or back again."""
    a, b, s = two(w)
    r, at = rt
    off = at - np.einsum('bij,bj->bi', r, JOINT)
    M = r[a] * s[:, None, None] + r[b] * (1 - s)[:, None, None]
    t = off[a] * s[:, None] + off[b] * (1 - s)[:, None]
    if back:
        return np.einsum('nij,nj->ni', np.linalg.inv(M), p - t)
    return np.einsum('nij,nj->ni', M, p) + t


class Cage:
    """Faces of four with a place on the pattern for each corner."""
    def __init__(self, p, f, w):
        self.p, self.f, self.w = p, f, w

    def normals(self, p=None):
        p = self.p if p is None else p
        n = np.zeros_like(p)
        fn = np.cross(p[self.f[:, 2]] - p[self.f[:, 0]], p[self.f[:, 3]] - p[self.f[:, 1]])
        for k in range(4):
            np.add.at(n, self.f[:, k], fn)
        return unit(n)

    def edges(self):
        e = np.sort(np.concatenate([self.f[:, [k, (k + 1) % 4]] for k in range(4)]), 1)
        e, n = np.unique(e, axis=0, return_counts=True)
        return e[e[:, 0] != e[:, 1]], n[e[:, 0] != e[:, 1]]

    def smooth(self, p, times, keep=None, much=0.5):
        e, _ = self.edges()
        deg = np.bincount(e.ravel(), minlength=len(p))[:, None]
        for _ in range(times):
            s = np.zeros_like(p)
            np.add.at(s, e[:, 0], p[e[:, 1]]), np.add.at(s, e[:, 1], p[e[:, 0]])
            q = p + (s / np.maximum(deg, 1) - p) * much
            p = q if keep is None else np.where(keep[:, None], p, q)
        return p


def cut(man, want):
    """The part of the suit whose faces' middles are wanted."""
    f = anatomy.FACES[man.faces('helper-tights')]
    f = f[want(man.p[f].mean(1), man.w[f].mean(1))]
    u, inv = np.unique(f, return_inverse=True)
    return Cage(man.p[u].copy(), inv.reshape(f.shape), man.w[u].copy())


def even(cage, times=40, hold=None):
    """Moves the places along the surface until the faces are of like size: the suit has many small ones across the breast, which would crumple."""
    from mathutils.bvhtree import BVHTree
    from mathutils import Vector
    tree = BVHTree.FromPolygons(cage.p.tolist(), [list(dict.fromkeys(q)) for q in cage.f.tolist()])
    e, k = cage.edges()
    keep = np.zeros(len(cage.p), bool)
    keep[np.unique(e[k == 1])] = True
    if hold is not None:
        keep |= hold
    p = cage.p
    for _ in range(times):
        p = cage.smooth(p, 1, keep)
        p = np.array([tree.find_nearest(Vector(q))[0] for q in p])
        p[keep] = cage.p[keep]
    w = cage.w.copy()                           # what holds them, where they are now
    for i in np.nonzero(~keep)[0]:
        at, _, face, _ = tree.find_nearest(Vector(p[i]))
        q = cage.f[face]
        d = 1 / (np.linalg.norm(cage.p[q] - p[i], axis=1) + 1e-4) ** 2
        w[i] = (cage.w[q] * d[:, None]).sum(0) / d.sum()
    cage.p, cage.w = p, w
    return cage


def loop(cage, at):
    """The open edge whose middle is nearest to `at`, as places in order, turning left round it seen from above."""
    e = {}
    for q in cage.f:
        for a, b in zip(q, np.roll(q, -1)):
            e[(a, b)] = 1
    nxt = {b: a for a, b in e if (b, a) not in e and a != b}
    out, best = None, 1e9
    while nxt:
        s = next(iter(nxt))
        r, x = [], s
        while x in nxt:
            r.append(x)
            x = nxt.pop(x)
        d = np.linalg.norm(cage.p[r].mean(0) - at)
        if d < best and len(r) > 6:
            out, best = r, d
    q = cage.p[out]
    c = q.mean(0)
    a = q - c
    return np.array(out if np.cross(a, np.roll(a, -1, 0))[:, 2].sum() > 0 else out[::-1])


# ---- The falling ----
def subdivide(p, f, extra=()):
    """Each face in four; the first places stay the first. extra: more columns that go with the places."""
    e = np.sort(np.concatenate([f[:, [k, (k + 1) % 4]] for k in range(4)]), 1)
    e, inv = np.unique(e, axis=0, return_inverse=True)
    inv = inv.reshape(4, -1).T + len(p)
    mid = len(p) + len(e) + np.arange(len(f))
    # Three-cornered faces keep one corner twice: their middle is that of the three
    grow = lambda a: np.concatenate([a, (a[e[:, 0]] + a[e[:, 1]]) / 2, a[f].mean(1)])
    out = np.concatenate([np.stack([f[:, k], inv[:, k], mid, inv[:, k - 1]], 1) for k in range(4)])
    return grow(p), out, [grow(a) for a in extra], e


def fall(name, body, body_f, start, rest, f, pin, frames=46, mass=0.30, stiff=15.0, bend=4.0, quality=7, thick=0.0035, shrink=0.0, own=True, damp=2.0, settle=16):
    """body, start: places at each of the steps of the movement (steps, n, 3); rest: the pattern, which gives the cloth its lengths; pin: how fast each place is held."""
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = bpy.context.scene
    s.render.fps = 24
    def mesh(n, p, faces):
        me = bpy.data.meshes.new(n)
        me.from_pydata(p[0].tolist(), [], [list(dict.fromkeys(q)) for q in faces.tolist()])
        o = bpy.data.objects.new(n, me)
        s.collection.objects.link(o)
        o.shape_key_add(name='Basis')
        each = (frames - settle) / (len(p) - 1)
        for i in range(1, len(p)):
            k = o.shape_key_add(name=f'k{i}')
            k.data.foreach_set('co', p[i].astype(np.float32).ravel())
            for j, v in ((i - 1, 0), (i, 1), (i + 1, 0)):
                if j < len(p):
                    k.value = v
                    k.keyframe_insert('value', frame=1 + j * each)
        for act in bpy.data.actions:
            for layer in act.layers:
                for strip in layer.strips:
                    for bag in strip.channelbags:
                        for c in bag.fcurves:
                            for q in c.keyframe_points:
                                q.interpolation = 'LINEAR'
        return o
    b = mesh('body', body, body_f)
    b.modifiers.new('hit', 'COLLISION')
    b.collision.thickness_outer, b.collision.cloth_friction, b.collision.damping = thick, 12, 0.2
    o = mesh(name, start, f)
    k = o.shape_key_add(name='pattern')
    k.data.foreach_set('co', rest.astype(np.float32).ravel())
    g = o.vertex_groups.new(name='pin')
    for i in np.nonzero(pin > 0)[0]:
        g.add([int(i)], float(pin[i]), 'REPLACE')
    c = o.modifiers.new('cloth', 'CLOTH')
    q = c.settings
    q.quality, q.mass, q.air_damping = quality, mass, 2.0
    q.tension_stiffness = q.compression_stiffness = stiff
    q.shear_stiffness, q.bending_stiffness = stiff * 0.3, bend
    q.tension_damping = q.compression_damping = damp
    q.shear_damping, q.bending_damping = damp, 0.5
    q.vertex_group_mass, q.pin_stiffness = 'pin', 4.0
    q.rest_shape_key = k
    q.shrink_min = shrink
    h = c.collision_settings
    h.collision_quality, h.distance_min, h.use_self_collision, h.self_distance_min, h.self_friction = 3, thick, own, 0.003, 8
    c.point_cache.frame_start, c.point_cache.frame_end = 1, frames
    s.frame_start, s.frame_end = 1, frames
    import time
    t = time.time()
    for i in range(1, frames + 1):
        s.frame_set(i)
    e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
    out = np.zeros(len(e.vertices) * 3, np.float32)
    e.vertices.foreach_get('co', out)
    out = out.reshape(-1, 3).astype(float)
    moved = np.linalg.norm(out - start[-1], axis=1)
    print(f'{name}: {len(out)} places, {time.time() - t:.0f} s, moved {moved.mean() * 1000:.0f} mm, at most {moved.max() * 1000:.0f}')
    return out


def hang_skirt(cage, z1, rows, table, waist):
    """A skirt from the open edge at the waist down to z1: rings of as many places as that edge has."""
    ring = loop(cage, V(0, 0, waist))
    base = cage.p[ring]
    c = np.array([0.0, 0.0])
    a = np.arctan2(base[:, 1] - c[1], base[:, 0] - c[0])
    P, F, W, n, last = [cage.p], [cage.f], [cage.w], len(cage.p), ring
    k = len(ring)
    for i in range(1, rows + 1):
        t = i / rows
        z = base[:, 2] * (1 - t) + z1 * t
        f, b, w = (np.interp(-z, -table[:, 0], table[:, j]) for j in (1, 2, 3))
        x, y = np.cos(a), np.sin(a)
        e = 2.0 / 2.25
        q = np.stack([np.where(x > 0, f, b) * np.sign(x) * np.abs(x) ** e, w * np.sign(y) * np.abs(y) ** e, z], 1)
        blend = float(smooth(0, 0.45, t))
        q[:, :2] = q[:, :2] * blend + base[:, :2] * 1.03 * (1 - blend)
        P.append(q)
        side = (q[:, 1] < 0).astype(int)
        ww = np.zeros((k, NB))
        leg = (0.62 + 0.18 * smooth(0.74, 0.50, z)) * smooth(0.99, 0.78, z) * smooth(0.0, 0.17, np.abs(q[:, 1]))
        ww[np.arange(k), THIGH + 3 * side], ww[:, HIPS] = leg, 1 - leg
        W.append(ww)
        now = n + np.arange(k)
        F.append(np.stack([last, now, np.roll(now, -1), np.roll(last, -1)], 1))
        last, n = now, n + k
    f = np.concatenate(F)
    # The skirt's faces look out, as the suit's do
    p = np.concatenate(P)
    s = f[len(cage.f)]
    out = np.cross(p[s[2]] - p[s[0]], p[s[3]] - p[s[1]]) @ (p[s].mean(0) * V(1, 1, 0))
    if out < 0:
        f[len(cage.f):] = f[len(cage.f):, ::-1]
    return Cage(p, f, np.concatenate(W)), len(cage.p)


SKIRT = np.array([(1.05, 0.128, 0.095, 0.158), (0.98, 0.150, 0.122, 0.184), (0.90, 0.166, 0.150, 0.205), (0.80, 0.176, 0.166, 0.218), (0.72, 0.182, 0.176, 0.226)])       # height: front, back, half the width


def on_(c, s):
    return c.w[:, [UPPER + 4 * s, FORE + 4 * s, HAND + 4 * s]].sum(1)[:, None]


def by_neck(c):
    """How far from the middle of the neck."""
    a, d = V(-0.018, 0, 1.46), unit(V(0.034, 0, 0.17))
    q = c - a
    return np.linalg.norm(q - np.outer(q @ d, d), axis=1)


def figure(man, ease=0.014):
    """How wide a skirt has to be to go over these hips: a table like SKIRT."""
    p = man.p[np.unique(anatomy.FACES[man.faces('helper-tights')])]
    p = p[np.abs(p[:, 1]) < 0.26]
    out, most = [], np.zeros(3)
    for z in (1.05, 1.0, 0.95, 0.90, 0.85, 0.80, 0.70, 0.55, 0.36):
        q = p[np.abs(p[:, 2] - z) < 0.018]
        now = np.array([q[:, 0].max(), -q[:, 0].min(), np.abs(q[:, 1]).max()]) + ease if z > 0.75 else most + 0.006
        most = np.maximum(most, now) if z < 1.0 else now
        out.append((z, *most))
    return np.array(out)


def jacket(man, hem=0.735, ease=(0.019, 0.017), waist=1.045, rows=5, table=None, belted=True):
    """A belted jacket to below the seat, sleeves to the wrist, open at the neck for a collar."""
    neck = lambda c: (c[:, 2] < np.where(c[:, 0] < -0.03, 1.476, 1.44)) | (by_neck(c) > 0.077) & (c[:, 2] < 1.535)
    arm = [UPPER, FORE, HAND, UPPER + 4, FORE + 4, HAND + 4]
    c = cut(man, lambda m, w: (w[:, arm].sum(1) > 0.5) | (m[:, 2] > 1.0) & neck(m))
    c = even(c)
    she = man.sex == 'female'
    c, first = hang_skirt(c, hem, rows, figure(man) if she else SKIRT if table is None else table, 1.0)
    onarm = np.clip(c.w[:, arm].sum(1) * 1.3, 0, 1)
    if she or not belted:                       # nothing hides the waist: no edge is to be seen there
        near = np.exp(-((c.p[:, 2] - 1.0) / 0.045) ** 2) * (onarm < 0.2)
        for _ in range(14):
            c.p = c.p + (c.smooth(c.p, 1) - c.p) * near[:, None]
    n = c.normals()
    p = c.smooth(c.p + n * 0.006, 3, keep=None)
    n = c.normals(p)
    keep_z = p[:, 2]
    # Fitted closely, as he starts; and as wide as it is cut
    full = np.where(p[:, 2] > waist, ease[0] * smooth(1.03, 1.16, p[:, 2]) * (1 - 0.72 * smooth(1.38, 1.47, p[:, 2])) + 0.004, 0.006) * (1 - onarm) + ease[1] * onarm
    if not belted:                              # it hangs from the shoulders, as wide at the waist as at the breast
        full = full + (0.030 * np.exp(-((p[:, 2] - 1.06) / 0.11) ** 2) + 0.006 * (p[:, 2] < 1.2)) * (1 - onarm)
    start = p + n * (0.35 * full)[:, None]
    rest = p + n * full[:, None]
    for s in (0, 1):                            # sleeves longer than the arm
        g = V(1, 1 - 2 * s, 1)
        d = ARM_DIR * g
        t = (rest - SHOULDER * g) @ d
        thin = on_(c, s) * smooth(0.30, 0.52, t)[:, None]           # they narrow to the cuff
        axis = SHOULDER * g + np.outer(t, d)
        rest = rest + (axis - rest) * 0.16 * thin
        on = c.w[:, [UPPER + 4 * s, FORE + 4 * s, HAND + 4 * s]].sum(1)
        rest += np.outer(np.clip(t, 0, 1) * 0.040 * on, d)
    up = (rest[:, 2] - waist) * (rest[:, 2] > waist) * (1 - onarm)
    rest[:, 2] += 0.035 * up                     # and the body longer than the back, so that it lies over the belt
    pin = np.zeros(len(p))
    pin[np.abs(p[:, 2] - waist) < 0.018] = 1.0
    pin = np.where(onarm < 0.3, pin, 0) if belted else np.zeros(len(p))
    e, k = c.edges()
    rim = np.unique(e[k == 1])
    rim = rim[p[rim, 2] > 1.40]
    pin[rim] = 1.0
    return c, start, rest, pin


def trousers(man, low=0.37, ease=0.020):
    """From the belt into the boots, over which they hang a little."""
    c = even(cut(man, lambda m, w: (m[:, 2] < 1.06) & (m[:, 2] > low) & (np.abs(m[:, 1]) < 0.3)), 25)
    p = c.smooth(c.p + c.normals() * 0.004, 2)
    n = c.normals(p)
    z = p[:, 2]
    full = ease * smooth(1.0, 0.92, z) * (0.35 + 0.65 * smooth(0.38, 0.50, z)) + 0.002
    rest = p + n * full[:, None]
    # Longer than the leg below the thigh, where they gather over the boot
    rest[:, 2] = z - 0.16 * (z < 0.72) * (0.72 - z)
    pin = np.zeros(len(p))
    pin[(z > 1.02) | (z < low + 0.025)] = 1.0
    return c, p + n * (0.4 * full)[:, None], rest, pin


LONG = np.array([(1.05, 0.136, 0.106, 0.166), (0.95, 0.166, 0.140, 0.198), (0.80, 0.190, 0.182, 0.232), (0.60, 0.212, 0.212, 0.262), (0.34, 0.236, 0.244, 0.292)])


def coat(man):
    """A greatcoat, belted: heavy, wide enough to go over the blouse, to the middle of the shin."""
    return jacket(man, 0.37, (0.030, 0.027), rows=11, table=LONG)


def sack(man):
    """A man's jacket, worn open or buttoned, without a belt."""
    return jacket(man, belted=False)


def sackcoat(man):
    return jacket(man, 0.37, (0.030, 0.027), rows=11, table=LONG, belted=False)


def long(man, ease=0.021):
    """Trousers that hang over the ankle boots."""
    c = even(cut(man, lambda m, w: (m[:, 2] < 1.06) & (m[:, 2] > 0.105) & (np.abs(m[:, 1]) < 0.3)), 25)
    p = c.smooth(c.p + c.normals() * 0.004, 3)
    n = c.normals(p)
    z = p[:, 2]
    full = ease * smooth(1.02, 0.92, z) + 0.016 * smooth(0.55, 0.22, z) + 0.002
    rest = p + n * full[:, None]
    rest[:, 2] = z - 0.055 * (z < 0.55) * (0.55 - z) / 0.45
    pin = (z > 1.02).astype(float)
    return c, p + n * (0.6 * full)[:, None], rest, pin


def skirt(man):
    """A woman's skirt, gathered at the waist, to the middle of the shin: wide cloth that falls in folds."""
    t, k = figure(man, 0.010), 44
    a, zs = -math.pi + (np.arange(k) + 0.5) * 2 * math.pi / k, np.concatenate([[1.06, 1.02], np.linspace(0.97, 0.36, 13)])
    P = []
    for z in zs:
        f, b, w = (np.interp(-z, -t[:, 0], t[:, j]) for j in (1, 2, 3))
        x, y = np.cos(a), np.sin(a)
        P.append(np.stack([np.where(x > 0, f, b) * np.sign(x) * np.abs(x) ** 0.92, w * np.sign(y) * np.abs(y) ** 0.92, np.full(k, z)], 1))
    F = [(i * k + j, (i + 1) * k + j, (i + 1) * k + (j + 1) % k, i * k + (j + 1) % k) for i in range(len(zs) - 1) for j in range(k)]
    c, first = Cage(np.concatenate(P), np.array(F), np.zeros((len(zs) * k, NB))), 0
    p = c.p + c.normals() * 0.004
    z = p[:, 2]
    k = 1 + 0.24 * smooth(0.98, 0.45, z)
    rest = p * np.stack([k, k, np.ones(len(p))], 1)
    side, on = (p[:, 1] < 0).astype(int), np.arange(len(p)) >= first         # it goes with the thighs, and below the knee a little with the shins
    out = smooth(0.0, 0.12, np.abs(p[:, 1]))
    w, i = np.zeros((len(p), NB)), np.arange(len(p))
    leg, shin = 0.72 * out * smooth(1.0, 0.72, z), 0.45 * out * smooth(0.62, 0.40, z)
    w[i, THIGH + 3 * side] = leg * (1 - shin)
    w[i, SHIN + 3 * side] = shin
    w[:, HIPS] = 1 - w.sum(1)
    c.w[on] = w[on]
    pin = (z > 0.985).astype(float)
    return c, p, rest, pin


WOMAN = dict(sex='female', age=0.2, weight=0.45, muscle=0.5)
GARMENTS = {'jacket': (jacket, 0.35), 'trousers': (trousers, 1.0), 'coat': (coat, 0.30), 'long': (long, 0.8), 'jacket_w': (jacket, 0.15, WOMAN), 'skirt_w': (skirt, 0.0, WOMAN), 'coat_w': (coat, 0.10, WOMAN),
            'sack': (sack, 0.20), 'sackcoat': (sackcoat, 0.15)}


def sew(name, man, steps=6, **more):
    c, start, rest, pin = GARMENTS[name][0](man, **more)
    f, w = c.f, c.w
    for _ in range(FINE):
        start, f2, (rest, w, pin), _ = subdivide(start, f, (rest, w, pin))
        f = f2
    pin = np.where(pin > 0.6, 1.0, 0)
    ways = [middle(i / (steps - 1), GARMENTS[name][1]) for i in range(steps)]
    skin = anatomy.FACES[man.faces('body')]
    u, inv = np.unique(skin, return_inverse=True)
    bw, bp = man.w[u], man.p[u]
    out = fall(name, np.stack([carry(bp, bw, r) for r in ways]), inv.reshape(skin.shape), np.stack([carry(start, w, r) for r in ways]), rest, f, pin)
    fine_ = Cage(out, f, w)
    out = fine_.smooth(out, 2, much=0.45)
    return dict(cage_f=c.f, cage_p=c.p, cage_w=c.w, f=f, w=w, start=start, fallen=out, p=carry(out, w, ways[-1], True), rest=rest, body=carry(bp, bw, ways[-1]), body_f=inv.reshape(skin.shape))


# ---- The pattern on the flat ----
def flat(cage, kind, upright):
    """Each piece of the pattern (faces of one kind) laid flat, in metres: places of the corners (faces, 4, 2), v upwards on the man, u to his left.
    upright: for each piece the direction that is up in it, and what is to the right of the picture."""
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True)
    out = np.zeros((len(cage.f), 4, 2))
    for k, (up, right, about) in enumerate(upright):
        on = np.nonzero(kind == k)[0]
        if not len(on):
            continue
        f = cage.f[on]
        u, inv = np.unique(f, return_inverse=True)
        inv = inv.reshape(f.shape)
        me = bpy.data.meshes.new('flat')
        polys = [list(dict.fromkeys(q)) for q in inv.tolist()]
        me.from_pydata(cage.p[u].tolist(), [], polys)
        o = bpy.data.objects.new('flat', me)
        bpy.context.scene.collection.objects.link(o)
        bpy.context.view_layer.objects.active = o
        o.select_set(True)
        me.uv_layers.new(name='uv')
        bpy.ops.object.mode_set(mode='EDIT')
        bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.uv.unwrap(method='ANGLE_BASED', margin=0.0, correct_aspect=False)
        bpy.ops.object.mode_set(mode='OBJECT')
        a = np.zeros(len(me.loops) * 2, np.float32)
        me.uv_layers['uv'].data.foreach_get('uv', a)
        a = a.reshape(-1, 2).astype(float)
        at = {}
        for poly, q in zip(me.polygons, inv.tolist()):
            for l in poly.loop_indices:
                at[(poly.index, me.loops[l].vertex_index)] = a[l]
        uv = np.array([[at[(i, v)] for v in q] for i, q in enumerate(inv.tolist())])
        p = cage.p[f]
        area = lambda x: 0.5 * np.abs(np.cross(np.pad(x[:, 2] - x[:, 0], [(0, 0), (0, 3 - x.shape[2])]), np.pad(x[:, 3] - x[:, 1], [(0, 0), (0, 3 - x.shape[2])]))).sum(-1).sum()
        uv *= np.sqrt(np.linalg.norm(np.cross(p[:, 2] - p[:, 0], p[:, 3] - p[:, 1]), axis=1).sum() / np.abs(np.cross(np.pad(uv[:, 2] - uv[:, 0], [(0, 0), (0, 1)]), np.pad(uv[:, 3] - uv[:, 1], [(0, 0), (0, 1)]))[:, 2]).sum())
        # Turned so that `up` points up and `right` to the right
        c, P = uv.reshape(-1, 2) - uv.reshape(-1, 2).mean(0), p.reshape(-1, 3) - p.reshape(-1, 3).mean(0)
        G = np.linalg.lstsq(np.c_[c, np.ones(len(c))], np.c_[P @ right, P @ up], rcond=None)[0][:2].T       # d(right, up) / d(u, v)
        U, _, Vt = np.linalg.svd(G)
        uv = (uv - uv.reshape(-1, 2).mean(0)) @ (U @ Vt).T
        q = uv.reshape(-1, 2)
        uv += [np.median((p.reshape(-1, 3) - about) @ right - q[:, 0]), np.median((p.reshape(-1, 3) - about) @ up - q[:, 1])]
        out[on] = uv
        bpy.data.objects.remove(o)
    return out


def whole(cage, kind):
    """Every piece in one: what lies apart from its largest part goes to the neighbours."""
    f = cage.f
    e = {}
    for i, q in enumerate(f):
        for a, b in zip(q, np.roll(q, -1)):
            if a != b:
                e.setdefault((min(a, b), max(a, b)), []).append(i)
    pairs = np.array([v for v in e.values() if len(v) == 2])
    for _ in range(4):
        root = np.arange(len(f))
        same = pairs[kind[pairs[:, 0]] == kind[pairs[:, 1]]]
        for _ in range(200):
            low = np.minimum(root[same[:, 0]], root[same[:, 1]])
            new = root.copy()
            np.minimum.at(new, same[:, 0], low), np.minimum.at(new, same[:, 1], low)
            if (new == root).all():
                break
            root = new
        out = kind.copy()
        for k in np.unique(kind):
            r, n = np.unique(root[kind == k], return_counts=True)
            for x in r[n < n.max()]:
                on = root == x
                near = [kind[b if on[a] else a] for a, b in pairs if on[a] != on[b]]
                if near:
                    out[on] = np.bincount(near).argmax()
        if (out == kind).all():
            break
        kind = out
    return kind


def pieces(name, cage, cage0):
    """Which piece of the pattern each face belongs to, and how the pieces stand."""
    k, ways = pieces_(name, cage)
    return whole(cage, k), ways


def pieces_(name, cage):
    m, w = cage.p[cage.f].mean(1), cage.w[cage.f].mean(1)
    n = np.cross(cage.p[cage.f[:, 2]] - cage.p[cage.f[:, 0]], cage.p[cage.f[:, 3]] - cage.p[cage.f[:, 1]])
    front, back = (V(0, 0, 1), V(0, 1, 0), V(0, 0, 0)), (V(0, 0, 1), V(0, -1, 0), V(0, 0, 0))
    if name in ('trousers', 'long'):                      # left leg before and behind, right leg before and behind
        x = np.interp(m[:, 2], [0.4, 0.5, 0.95, 1.05], [-0.02, -0.005, 0.0, 0.02])
        k = (m[:, 1] < 0) * 2 + (m[:, 0] < x)
        return k, [front, back, front, back]
    if name == 'skirt_w':
        return (m[:, 0] < 0.0).astype(int), [front, back]
    out = np.zeros(len(m), int)
    ways = [front, back, None, None, None, None, front, back]        # breast, back, left sleeve outside and inside, right sleeve, skirt before and behind
    out[:] = m[:, 0] < np.interp(m[:, 2], [1.0, 1.2, 1.40, 1.45, 1.50], [0.02, 0.0, -0.02, -0.035, -0.035])
    for s in (0, 1):
        g = V(1, 1 - 2 * s, 1)
        d = ARM_DIR * g
        side = np.cross(d, V(1, 0, 0)) * (1 - 2 * s) * -1             # away from the body
        arm = w[:, [UPPER + 4 * s, FORE + 4 * s, HAND + 4 * s]].sum(1) > 0.5
        q = (m - SHOULDER * g) @ side
        out[arm] = np.where(q > 0.002, 2 + 2 * s, 3 + 2 * s)[arm]
        ways[2 + 2 * s] = (-d, V(1, 0, 0) * -(1 - 2 * s), SHOULDER * g)
        ways[3 + 2 * s] = (-d, V(1, 0, 0) * (1 - 2 * s), SHOULDER * g)
    skirt = cage.f.min(1) >= 0
    skirt = m[:, 2] < 0.995
    skirt &= w[:, [UPPER, FORE, HAND, UPPER + 4, FORE + 4, HAND + 4]].sum(1) < 0.5
    out[skirt] = np.where(m[:, 0] > 0.0, 6, 7)[skirt]
    return out, ways


def keep(file, d):
    """Into git with it: the cage, what holds it, the pattern, and where the cloth came to rest, to a thirtieth of a millimetre. The rest follows from these."""
    lo, hi = d['p'].min(0), d['p'].max(0)
    np.savez_compressed(file, cage_p=d['cage_p'].astype(np.float32), cage_f=d['cage_f'].astype(np.uint16), cage_w=d['cage_w'].astype(np.float16), uv=d['uv'].astype(np.float32), piece=d['piece'].astype(np.uint8),
                        lo=lo, hi=hi, p=np.round((d['p'] - lo) / (hi - lo) * 65535).astype(np.uint16))


@functools.lru_cache(None)
def sewn(name):
    """A garment as keep() left it, with the fine faces and what holds them."""
    d = np.load(os.path.join(os.environ.get('SEWN', SEWN), name + '.npz'))
    out = {k: d[k].astype(int if d[k].dtype.kind in 'ui' else float) for k in ('cage_p', 'cage_f', 'cage_w', 'uv', 'piece')}
    out['p'] = d['lo'] + d['p'] / 65535.0 * (d['hi'] - d['lo'])
    p, f, w = out['cage_p'], out['cage_f'], out['cage_w'] / out['cage_w'].sum(1, keepdims=True)
    for _ in range(FINE):
        p, f, (w,), _ = subdivide(p, f, (w,))
    return {**out, 'f': f, 'w': w, 'cage_w': out['cage_w'] / out['cage_w'].sum(1, keepdims=True)}


if __name__ == '__main__':
    args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    to, flats = SEWN, '--flat' in args          # --flat: only the pattern again
    args = [a for a in args if a != '--flat']
    if args and args[0].startswith('/'):
        to = args.pop(0)
    os.makedirs(to, exist_ok=True)
    usual = anatomy.Man()
    for n in args or GARMENTS:
        man = anatomy.Man(**GARMENTS[n][2]) if len(GARMENTS[n]) > 2 else usual
        f = os.path.join(to, n + '.npz')
        d = sewn(n) if flats else sew(n, man)
        c = Cage(d['cage_p'], d['cage_f'], d['cage_w'])
        kind, ways = pieces(n, c, c)
        d['uv'], d['piece'] = flat(c, kind, ways), kind
        keep(f, d)
