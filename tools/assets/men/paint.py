"""The picture all men, horses and small arms are painted with: cloth with its seams, pockets and folds, faces, leather, wood and steel.
Everything is worked out here from numbers; nothing is copied. Cloth is painted as a height, and light and shadow follow from it.
rgb multiplies the tint where alpha is 1; where alpha is 0 the picture's own colour stands."""
import math
import numpy as np
from kit import ATLAS, Chart, TAU, smooth, srgb

C = {}                                          # name -> Chart
JOBS = []


def chart(name, w, h):
    C[name] = Chart(0, 0, w, h)                 # its place is given by layout(), once all are known

    def keep(f):
        JOBS.append((name, f))
        return f
    return keep


def layout():
    """Lays the charts out in rows, the highest first, each in the first row that has room for it."""
    rows, low = [], 0                           # a row: [its top, how far it is filled]
    for name in sorted(C, key=lambda k: (-C[k].h, -C[k].w, k)):
        c = C[name]
        row = next((r for r in rows if r[1] + c.w <= ATLAS), None)
        if row is None:
            row = [low, 0]
            rows.append(row)
            low += c.h + 4
        c.x, c.y = row[1], row[0]
        row[1] += c.w + 4
    assert low - 4 <= ATLAS, f'the picture is full: {low - 4} rows'


# ---- Noise and light ----
def lay(out, k, own, usual):
    """Lays something of its own colour over a tinted picture, thinly where k is small. A texel has one colour and one share of the tint, so the
    mixture is right only for one tint: the usual lightness of what this picture is used for (cloth 0.17, black leather 0.03, skin 0.45...)."""
    k = np.clip(np.asarray(k, float), 0, 1)
    k = k[..., None] if k.ndim == out.ndim - 1 else k
    a = out[..., 3:].copy()
    u = usual * a + (1 - a)
    share = k + u * (1 - k)
    out[..., :3] = (out[..., :3] * u * (1 - k) + np.asarray(own) * k) / share
    out[..., 3:] = a * (1 - k)
    return out


def blur(a, r, wrap=True):
    """Three boxes make a bell. Round about in x, held at the edge in y."""
    for _ in range(3):
        for ax, n in ((1, max(1, int(r))), (0, max(1, int(r)))):
            pad = [(0, 0), (0, 0)]
            pad[ax] = (n, n)
            b = np.pad(a, pad, mode='wrap' if ax == 1 and wrap else 'edge')
            c = np.cumsum(np.insert(b, 0, 0, axis=ax), axis=ax)
            k = 2 * n + 1
            a = (np.take(c, range(k, c.shape[ax]), ax) - np.take(c, range(0, c.shape[ax] - k), ax)) / k
    return a


def noise(shape, cells, seed, octaves=4, stretch=(1, 1)):
    """Soft noise in -1..1, round about in x."""
    h, w = shape
    r = np.random.default_rng(seed)
    out, amp, tot = np.zeros(shape), 1.0, 0.0
    for o in range(octaves):
        ny, nx = max(2, int(cells * stretch[1] * 2 ** o)), max(2, int(cells * stretch[0] * 2 ** o))
        g = r.uniform(-1, 1, (ny + 1, nx))
        y, x = np.linspace(0, ny - 1e-6, h), np.arange(w) * nx / w
        yi, xi = y.astype(int), x.astype(int)
        fy, fx = (y - yi)[:, None], (x - xi)[None]
        fy, fx = fy * fy * (3 - 2 * fy), fx * fx * (3 - 2 * fx)
        a, b = g[yi][:, xi], g[yi][:, (xi + 1) % nx]
        c, d = g[yi + 1][:, xi], g[yi + 1][:, (xi + 1) % nx]
        out += amp * ((a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy)
        tot += amp
        amp *= 0.55
    return out / tot


class Cloth:
    """A piece of cloth of so many metres; height in millimetres, x from the middle to the left, z up."""
    def __init__(self, ch, width, z0, z1, seed=1):
        self.w, self.h = ch.w, ch.h
        self.px = ch.h / (z1 - z0)
        u, v = (np.arange(ch.w) + 0.5) / ch.w, 1 - (np.arange(ch.h) + 0.5) / ch.h
        self.u, self.x, self.z = np.broadcast_to(u, (ch.h, ch.w)), np.broadcast_to((u - 0.5) * width, (ch.h, ch.w)), np.broadcast_to((z0 + v * (z1 - z0))[:, None], (ch.h, ch.w))
        self.height = noise((ch.h, ch.w), 5, seed, 3) * 1.2
        self.own = np.zeros((ch.h, ch.w, 4))                # colours that are not the cloth's, with how much they cover
        self.dark = np.ones((ch.h, ch.w))
        self.seed = seed

    def line(self, x0, z0, x1, z1):
        dx, dz = x1 - x0, z1 - z0
        t = np.clip(((self.x - x0) * dx + (self.z - z0) * dz) / (dx * dx + dz * dz + 1e-12), 0, 1)
        return np.hypot(self.x - x0 - t * dx, self.z - z0 - t * dz), t

    def seam(self, x0, z0, x1, z1, depth=1.6, wide=0.0035):
        self.height -= depth * np.exp(-(self.line(x0, z0, x1, z1)[0] / wide) ** 2)

    def fold(self, x0, z0, x1, z1, high=5.0, wide=0.02, taper=True):
        d, t = self.line(x0, z0, x1, z1)
        self.height += high * np.exp(-(d / wide) ** 2) * (np.sin(np.clip(t, 0.04, 0.96) * math.pi) ** 0.7 if taper else 1)

    def patch(self, x, z0, z1, wide, high=2.2, scallop=0.0, corner=0.012, edge=0.0025):
        """Something sewn on: a pocket or, with a scalloped lower edge, its flap."""
        low = z0 + scallop * (np.abs(self.x - x) / (wide / 2)) ** 2 - scallop * 0.9 * np.exp(-((self.x - x) / 0.012) ** 2) * 0.6
        dx, dz = np.abs(self.x - x) - wide / 2 + corner, np.maximum(low - self.z, self.z - z1) + corner
        d = np.hypot(np.maximum(dx, 0), np.maximum(dz, 0)) + np.minimum(np.maximum(dx, dz), 0) - corner
        self.height += high * smooth(edge, -edge, d)
        self.dark *= 1 - 0.38 * np.exp(-((d - edge * 1.2) / (edge * 1.3)) ** 2)
        return d

    def button(self, x, z, r=0.0095, colour='#8c8f88'):
        d = np.hypot(self.x - x, self.z - z)
        self.dark *= 1 - 0.45 * np.exp(-((d - r * 1.15) / (r * 0.35)) ** 2)
        self.stain(d < r, srgb(colour) * 1.0)
        self.height += 2.5 * smooth(r, r * 0.4, d)

    def stain(self, where, colour, much=1.0):
        k = (np.asarray(where, float) * much)[..., None]
        self.own[..., :3] = self.own[..., :3] * (1 - k) + np.asarray(colour) * k
        self.own[..., 3:] = self.own[..., 3:] * (1 - k) + k

    def finish(self, strength=1.0, weave=0.05, mean=0.80, usual=0.17):
        h, px = self.height, self.px
        hollow = np.clip((h - blur(h, px * 0.014)) * 0.085, -0.4, 0.3) + np.clip((h - blur(h, px * 0.004)) * 0.10, -0.3, 0.2)
        slope = np.gradient(blur(h, 1), axis=0) * px / 1000             # down the picture is down the man: what faces up is lighter
        light = np.clip(1 + strength * (hollow - 0.30 * np.clip(-slope, -0.9, 0.9)), 0.35, 1.5)
        r = np.random.default_rng(self.seed + 77)
        grain = blur(r.normal(0, 1, h.shape), 1) * weave * 2.2 + noise(h.shape, 7, self.seed + 5, 4) * 0.06
        light = np.clip(light * self.dark * (1 + grain) * mean, 0, 1)
        out = np.ones((*h.shape, 4))
        out[..., :3] = light[..., None]
        return lay(out, self.own[..., 3:], self.own[..., :3] * np.clip(light / mean, 0, 1.4)[..., None], usual)


# ---- Upper bodies ----  the seam is at the back; the front is the middle of the picture
CHEST_W, SKIRT_W = 1.02, 1.16                   # round about, metres
UPPER_Z, SKIRT_Z = (1.02, 1.50), (0.72, 1.04)


def drape(c, seed, belt=1.045, amount=1.0):
    """How a belted jacket falls: pulled in at the belt, full above it, drag lines from the armpits, a hollow down the back."""
    r = np.random.default_rng(seed)
    for i in range(26):                                                 # gathers rising from the belt
        x = -0.5 + i / 26 * 1.02 + r.normal(0, 0.008)
        c.fold(x, belt - 0.005, x + r.normal(0, 0.03), belt + r.uniform(0.05, 0.14), amount * r.uniform(2.5, 6), r.uniform(0.008, 0.014))
    for s in (-1, 1):
        for k in range(4):                                              # from the armpit across the front and the back
            c.fold(s * 0.235, 1.33 - k * 0.035, s * (0.10 + 0.02 * k), 1.27 - k * 0.055 + r.normal(0, 0.01), amount * r.uniform(2, 4.5), 0.012)
            c.fold(s * 0.275, 1.33 - k * 0.035, s * (0.40 + 0.015 * k), 1.24 - k * 0.05 + r.normal(0, 0.01), amount * r.uniform(2, 4.5), 0.013)
        c.seam(s * 0.255, 1.02, s * 0.255, 1.36)
        c.fold(s * 0.10, 1.475, s * 0.22, 1.42, 2.5, 0.010)


def skirt(c, seed, flare=1.0):
    r = np.random.default_rng(seed)
    for i in range(22):
        x = -0.56 + i / 22 * 1.16 + r.normal(0, 0.012)
        c.fold(x, 1.03, x * 1.02 + r.normal(0, 0.012), r.uniform(0.74, 0.90), flare * r.uniform(2, 6), r.uniform(0.010, 0.020))
    c.seam(-0.6, 0.735, 0.6, 0.735, 1.2)
    c.dark *= 0.86 + 0.14 * smooth(0.72, 0.86, c.z)                     # dust and wear at the hem
    c.dark *= 1 - 0.35 * smooth(0.985, 1.03, c.z)                       # under the belt


@chart('german_upper', 1024, 512)
def _(ch):
    c = Cloth(ch, CHEST_W, *UPPER_Z, seed=11)
    drape(c, 1)
    c.seam(0.012, 1.02, 0.012, 1.45, 1.8)
    c.dark *= 1 - 0.25 * np.exp(-((c.x - 0.014) / 0.004) ** 2) * (c.z < 1.45)
    for s in (-1, 1):                                                   # pleated breast pockets with scalloped flaps
        c.patch(s * 0.105, 1.165, 1.315, 0.125, 2.0)
        c.fold(s * 0.105, 1.165, s * 0.105, 1.29, 2.2, 0.010, False)
        c.patch(s * 0.105, 1.268, 1.325, 0.132, 2.6, 0.016)
        c.button(s * 0.105, 1.283)
    for z in (1.085, 1.17, 1.255, 1.34, 1.425):
        c.button(0, z)
    c.seam(0.5, 1.02, 0.5, 1.46), c.seam(-0.5, 1.02, -0.5, 1.46)
    return c.finish()


@chart('german_skirt', 1024, 320)
def _(ch):
    c = Cloth(ch, SKIRT_W, *SKIRT_Z, seed=12)
    skirt(c, 2)
    c.seam(0.012, 0.72, 0.012, 1.04, 1.8)
    for s in (-1, 1):
        c.patch(s * 0.165, 0.765, 0.955, 0.175, 2.6)
        c.patch(s * 0.165, 0.885, 0.965, 0.182, 3.0, 0.018)
        c.button(s * 0.165, 0.902)
    c.button(0, 0.985)
    c.seam(0.575, 0.72, 0.575, 0.95, 3, 0.005)
    return c.finish()


def limb_cloth(ch, width, length, seed, folds, cuff=None):
    """A sleeve or a trouser leg; z runs from the lower end up. folds: (height along it, how strong, how many)."""
    c = Cloth(ch, width, 0, length, seed)
    r = np.random.default_rng(seed)
    for z, high, count in folds:
        for i in range(count):
            x, zz = r.uniform(-0.5, 0.5) * width, z + r.normal(0, 0.035)
            l, lean = r.uniform(0.10, 0.22) * width / 0.4, r.uniform(-0.5, 0.5)
            for wrap in (-width, 0, width):
                c.fold(x - l / 2 + wrap, zz - l * lean / 2, x + l / 2 + wrap, zz + l * lean / 2, high * r.uniform(0.5, 1), r.uniform(0.009, 0.016))
    for s in (-0.25, 0.25):
        c.seam(s * width, 0, s * width, length, 1.0)
    if cuff:
        c.patch(0, 0, cuff, width * 2, 1.6)
    return c


@chart('sleeve', 448, 640)
def _(ch):
    return limb_cloth(ch, 0.40, 0.60, 21, [(0.30, 6, 9), (0.23, 5, 6), (0.08, 4, 5), (0.44, 3.5, 5), (0.54, 3, 4)], 0.09).finish(1.05)


@chart('trouser', 512, 640)
def _(ch):                                      # from the boot (0) to the hip (0.58)
    c = limb_cloth(ch, 0.50, 0.60, 22, [(0.06, 8, 10), (0.13, 6, 8), (0.20, 4, 5), (0.33, 4, 5), (0.50, 4, 5)])
    c.dark *= 0.80 + 0.20 * smooth(0.0, 0.22, c.z)
    c.stain(smooth(0.16, 0.02, c.z + 0.05 * noise(c.z.shape, 8, 9)), srgb('#6b5a41'), 0.30)
    return c.finish(1.05)


@chart('puttee', 512, 320)
def _(ch):                                      # wound from the ankle to the knee
    c = Cloth(ch, 0.36, 0, 0.36, 23)
    turn = (c.z + c.x / 0.36 * 0.045) / 0.045
    f = turn - np.floor(turn)
    c.height += 3.0 * f
    c.dark *= 1 - 0.45 * np.exp(-(f / 0.12) ** 2)
    c.stain(smooth(0.14, 0.0, c.z + 0.05 * noise(c.z.shape, 8, 9)), srgb('#6b5a41'), 0.40)
    return c.finish(0.8)


# ---- Skin ----
HEAD_Z = (1.44, 1.78)


def face(ch, soft):
    """Round about as phi from the back over the right to the left; a face of about thirty, unshaved for two days; soft: a woman's or a child's."""
    u, v = (np.arange(ch.w) + 0.5) / ch.w, 1 - (np.arange(ch.h) + 0.5) / ch.h
    a = np.broadcast_to((u - 0.5) * TAU, (ch.h, ch.w))                  # 0 in front, left is positive
    z = np.broadcast_to((HEAD_Z[0] + v * (HEAD_Z[1] - HEAD_Z[0]))[:, None], (ch.h, ch.w))
    g = lambda x, s: np.exp(-(x / s) ** 2)
    n1 = noise(a.shape, 9, 31, 4)
    skin = np.ones((*a.shape, 3)) * 0.80
    m = np.abs(a)
    red = g(m - 0.62, 0.30) * g(z - 1.630, 0.022) * 0.8 + g(a, 0.16) * g(z - 1.628, 0.014) * 0.7 + g(m - 1.55, 0.12) * g(z - 1.655, 0.035) * 0.6
    skin *= 1 - red[..., None] * np.array([0.0, 0.22, 0.24])
    beard = smooth(1.625, 1.60, z + 0.012 * np.cos(a * 1.2)) * smooth(1.548, 1.565, z) * smooth(1.45, 1.2, m)
    skin *= 1 - (0 if soft else 1) * beard[..., None] * np.array([0.26, 0.24, 0.20])
    dark = 1 - (0.38 if soft else 0.55) * g(m - 0.34, 0.24) * g(z - 1.674, 0.013)           # eye sockets
    dark = dark * (1 - 0.50 * g(m - 0.15, 0.065) * g(z - 1.648, 0.028)) * (1 - (0.08 if soft else 0.30) * g(m - 0.85, 0.22) * g(z - 1.605, 0.022)) * (1 - 0.42 * g(a, 0.17) * g(z - 1.617, 0.0045))
    dark = dark * (1 - 0.22 * g(m - 0.42, 0.07) * g(z - 1.612, 0.016)) * (1 - 0.25 * g(a, 0.20) * g(z - 1.583, 0.005))
    dark = dark * (1 - 0.55 * smooth(1.556, 1.535, z) * smooth(1.6, 0.9, m)) * (1 + 0.22 * g(a, 0.06) * g(z - 1.640, 0.026)) * (1 + 0.18 * g(m - 0.62, 0.22) * g(z - 1.647, 0.010))
    skin = np.clip(skin * dark[..., None] * (1 + 0.07 * n1[..., None]), 0, 1)
    out = np.concatenate([skin, np.ones((*a.shape, 1))], -1)

    put = lambda k, colour: lay(out, k, colour, 0.45)
    e = ((m - 0.345) / 0.145) ** 2 + ((z - 1.668 - 0.002 * np.cos((m - 0.345) * 9)) / 0.0062) ** 2
    put(smooth(1.5, 0.9, e), srgb('#b9ada0'))
    put(smooth(0.066, 0.052, np.hypot((m - 0.345) * 0.095, z - 1.668) * 10), srgb('#3c4650'))
    put(g(z - 1.6755 + ((m - 0.345) * 0.022) ** 2 * 14, 0.0022) * (np.abs(m - 0.345) < 0.17) * 0.9, srgb('#2a1c14'))
    put(g(z - 1.692 + (m - 0.30) ** 2 * 0.035, 0.0042) * smooth(0.60, 0.50, m) * smooth(0.10, 0.17, m) * (0.45 if soft else 0.75), srgb('#3a2a1c'))
    put(g(z - 1.6005 - 0.003 * np.cos(a * 14) * (m < 0.2), 0.0048) * smooth(0.30, 0.20, m) * (0.85 if soft else 0.6), srgb('#a4544a' if soft else '#9a5a4c'))
    put(g(z - 1.6015, 0.0013) * smooth(0.31, 0.24, m) * 0.8, srgb('#4c241e'))
    ear = ((m - 1.56) / 0.15) ** 2 + ((z - 1.655) / 0.031) ** 2
    out[..., :3] *= (1 - 0.35 * np.exp(-((ear - 1) / 0.35) ** 2) - 0.25 * smooth(0.5, 0.1, ear))[..., None]
    line = 1.712 - 0.045 * smooth(1.05, 1.35, m) - 0.075 * smooth(1.70, 1.95, m) - 0.012 * smooth(2.4, 3.1, m)
    hair = smooth(-0.004, 0.004, z - line + 0.004 * noise(a.shape, 40, 33, 2)) * (ear > 1.0)
    strand = 0.75 + 0.35 * noise(a.shape, 30, 34, 3, (4, 0.6))
    put(hair, srgb('#3a2a1e') * 1.0)
    out[..., :3] *= np.where(hair > 0.5, strand, 1)[..., None]
    return np.clip(out, 0, 1)


@chart('head', 768, 640)
def _(ch):
    return face(ch, False)


@chart('head_soft', 768, 640)
def _(ch):
    return face(ch, True)


@chart('hand', 256, 256)
def _(ch):                                      # u round about from the palm, v from the fingertips to the wrist
    u, v = np.meshgrid((np.arange(ch.w) + 0.5) / ch.w, 1 - (np.arange(ch.h) + 0.5) / ch.h)
    l = 0.80 * (1 + 0.08 * noise(u.shape, 8, 41))
    f = np.abs(((u * 8) % 1) - 0.5)
    l = l * (1 - 0.45 * np.exp(-((0.5 - f) / 0.09) ** 2) * smooth(0.62, 0.50, v))
    for k in (0.18, 0.36, 0.54):
        l = l * (1 - 0.18 * np.exp(-((v - k) / 0.016) ** 2))
    out = np.ones((*u.shape, 4))
    out[..., :3] = l[..., None] * np.array([1, 0.92, 0.90])
    return np.clip(out, 0, 1)


# ---- Stuffs that serve many things ----
def stuff(ch, seed, cells=6, rough=0.12, grain=0.04, stretch=(1, 1), mean=0.80):
    r = np.random.default_rng(seed)
    l = mean * (1 + rough * noise((ch.h, ch.w), cells, seed, 5, stretch) + grain * r.normal(0, 1, (ch.h, ch.w)))
    out = np.ones((ch.h, ch.w, 4))
    out[..., :3] = np.clip(l, 0, 1)[..., None]
    return out


def rim(out, wide=0.05, dark=0.55, light=None):
    """Worn edges: darker or lighter towards the border."""
    h, w = out.shape[:2]
    u, v = np.meshgrid((np.arange(w) + 0.5) / w, (np.arange(h) + 0.5) / h)
    d = np.minimum(np.minimum(u, 1 - u) * w / h, np.minimum(v, 1 - v))
    k = np.exp(-(d / wide) ** 2)
    out[..., :3] *= (1 - (1 - dark) * k)[..., None]
    return u, v


@chart('plain', 64, 64)
def _(ch):
    return stuff(ch, 1, 2, 0, 0)


@chart('cloth', 256, 256)
def _(ch):
    return stuff(ch, 51, 5, 0.12, 0.05)


@chart('kerchief', 512, 256)
def _(ch):                                      # a printed kerchief: small sprigs, and a border of two lines along its edge, which is below
    out = stuff(ch, 57, 5, 0.12, 0.05)
    h, w = out.shape[:2]
    x, y = np.meshgrid((np.arange(w) + 0.5) / w * 22, 1 - (np.arange(h) + 0.5) / h)
    b = y * 13
    r, a = np.hypot((x + 0.5 * (np.floor(b) % 2)) % 1 - 0.5, b % 1 - 0.5), np.arctan2(b % 1 - 0.5, (x + 0.5 * (np.floor(b) % 2)) % 1 - 0.5)
    k = smooth(0.30, 0.24, r / (0.86 + 0.14 * np.cos(5 * a))) * smooth(0.05, 0.09, r) * (y > 0.17)      # five petals
    line = np.maximum(smooth(0.012, 0.006, np.abs(y - 0.055)), smooth(0.020, 0.012, np.abs(y - 0.110)))
    out[..., :3] *= (0.90 + 0.55 * np.maximum(k, line))[..., None]
    return np.clip(out, 0, 1)


@chart('canvas', 256, 256)
def _(ch):
    out = stuff(ch, 52, 6, 0.14, 0.07)
    rim(out, 0.03, 0.72)
    return out


@chart('leather', 256, 256)
def _(ch):
    out = stuff(ch, 53, 8, 0.25, 0.05, mean=0.72)
    rim(out, 0.03, 0.70)
    return out


@chart('strap', 64, 512)
def _(ch):
    out = stuff(ch, 54, 6, 0.2, 0.05, (0.3, 3))
    u = np.abs((np.arange(ch.w) + 0.5) / ch.w - 0.5) * 2
    out[..., :3] *= (1 - 0.35 * smooth(0.75, 1.0, u))[None, :, None]
    return out


@chart('wood', 512, 256)
def _(ch):                                      # the grain runs along u
    out = stuff(ch, 55, 10, 0.30, 0.03, (0.35, 6), mean=0.75)
    return out


@chart('steel', 256, 256)
def _(ch):
    out = stuff(ch, 56, 7, 0.22, 0.03, mean=0.72)
    return out


@chart('helmet', 512, 384)
def _(ch):                                      # painted steel: scuffed and dusty, chipped along the rim (v = 0)
    out = stuff(ch, 57, 6, 0.10, 0.03, mean=0.80)
    v = 1 - (np.arange(ch.h) + 0.5) / ch.h
    n = noise((ch.h, ch.w), 24, 58, 3)
    chip = np.clip(smooth(0.50, 0.60, n) * 0.35 + smooth(0.10, 0.32, n) * np.exp(-((v - 0.16) / 0.03) ** 2)[:, None] * 0.8, 0, 1)
    lay(out, chip, srgb('#3e3d38'), 0.08)
    out[..., :3] *= (0.86 + 0.14 * smooth(0.0, 0.5, v))[:, None, None]
    return out


@chart('boot', 512, 256)
def _(ch):                                      # shaft: v up, wrinkled at the ankle, dusty below
    c = Cloth(ch, 0.36, 0, 0.36, 61)
    r = np.random.default_rng(61)
    for z, high, n in ((0.04, 7, 7), (0.09, 5, 6), (0.16, 3, 4)):
        for i in range(n):
            x, zz = r.uniform(-0.18, 0.18), z + r.normal(0, 0.012)
            c.fold(x - 0.05, zz + r.normal(0, 0.01), x + 0.05, zz, high, 0.007)
    c.seam(-0.18, 0, -0.18, 0.36, 2), c.seam(0.18, 0, 0.18, 0.36, 2)
    c.stain(smooth(0.22, 0.0, c.z + 0.09 * noise(c.z.shape, 7, 62)), srgb('#5f5038'), 0.45)
    return c.finish(1.0, 0.03, 0.75, 0.03)


@chart('foot', 256, 256)
def _(ch):                                      # u round about from under the sole, v from heel to toe
    out = stuff(ch, 63, 7, 0.25, 0.04, mean=0.72)
    u, v = np.meshgrid((np.arange(ch.w) + 0.5) / ch.w, 1 - (np.arange(ch.h) + 0.5) / ch.h)
    under = np.minimum(u, 1 - u)
    out[..., :3] *= (1 - 0.45 * np.exp(-((under - 0.17) / 0.02) ** 2))[..., None]
    for k in (0.60, 0.655, 0.70):
        out[..., :3] *= (1 - 0.35 * np.exp(-((v - k - 0.02 * np.cos(u * TAU)) / 0.010) ** 2) * smooth(0.3, 0.4, under))[..., None]
    k = np.clip(smooth(0.36, 0.12, under + 0.12 * noise(u.shape, 8, 64)) * 0.6, 0, 1)
    lay(out, k, srgb('#5f5038') * 0.8, 0.04)
    return out


@chart('pouch', 192, 192)
def _(ch):                                      # a cartridge pouch: flap, strap and stud
    out = stuff(ch, 65, 6, 0.2, 0.05, mean=0.75)
    u, v = rim(out, 0.06, 0.55)
    v = 1 - v
    out[..., :3] *= (1 - 0.5 * np.exp(-((v - 0.42 - 0.10 * np.abs(u - 0.5)) / 0.02) ** 2))[..., None]
    out[..., :3] *= (1 - 0.35 * np.exp(-((np.abs(u - 0.5) - 0.09) / 0.018) ** 2) * (v < 0.6) * (v > 0.12))[..., None]
    k = smooth(0.05, 0.035, np.hypot(u - 0.5, v - 0.22))[..., None]
    out[..., :3] = out[..., :3] * (1 - k) + srgb('#a8a79c') * k
    out[..., 3:] *= 1 - k
    return out


@chart('bag', 256, 256)
def _(ch):                                      # bread bag: flap to a third, two straps with buttons
    out = stuff(ch, 66, 6, 0.16, 0.07)
    u, v = rim(out, 0.05, 0.62)
    v = 1 - v
    out[..., :3] *= (1 - 0.5 * np.exp(-((v - 0.30 + 0.05 * np.cos((u - 0.5) * 5)) / 0.018) ** 2))[..., None]
    for x in (0.25, 0.75):
        s = smooth(0.045, 0.035, np.abs(u - x)) * (v > 0.12)
        out[..., :3] *= (1 - 0.45 * s)[..., None]
    out[..., :3] *= (1 + 0.10 * noise(u.shape, 5, 67))[..., None]
    return np.clip(out, 0, 1)


@chart('tin', 512, 256)
def _(ch):                                      # the gas mask's fluted tin; u round about, v along
    out = stuff(ch, 68, 6, 0.12, 0.03, mean=0.78)
    u, v = np.meshgrid((np.arange(ch.w) + 0.5) / ch.w, 1 - (np.arange(ch.h) + 0.5) / ch.h)
    f = np.cos(u * TAU * 16)
    body = smooth(0.06, 0.09, v) * smooth(0.78, 0.75, v)
    out[..., :3] *= (1 + 0.28 * f * body)[..., None]
    out[..., :3] *= (1 - 0.55 * np.exp(-((v - 0.80) / 0.012) ** 2))[..., None]
    return np.clip(out, 0, 1)


@chart('hide', 256, 256)
def _(ch):                                      # the pack's flap of calf skin, hair on
    out = stuff(ch, 69, 7, 0.25, 0.10, (2, 0.7))
    n = noise((ch.h, ch.w), 3, 70, 3)
    k = smooth(0.12, 0.2, n)[..., None] * 0.7
    out[..., :3] = out[..., :3] * (1 - k) + out[..., :3] * np.array([1.25, 1.42, 1.65]) * k     # paler, not redder
    rim(out, 0.05, 0.6)
    return np.clip(out, 0, 1)


@chart('straps', 128, 256)
def _(ch):                                      # shoulder strap: dark with a pale edge
    out = stuff(ch, 71, 4, 0.08, 0.04)
    u, v = np.meshgrid((np.arange(ch.w) + 0.5) / ch.w, 1 - (np.arange(ch.h) + 0.5) / ch.h)
    d = np.minimum(np.minimum(u, 1 - u) * 0.5, 1 - v)
    k = smooth(0.060, 0.045, d)[..., None]
    out[..., :3] = out[..., :3] * (1 - k) + srgb('#a9a89b') * k
    out[..., 3:] *= 1 - k
    return out


@chart('collar', 256, 64)
def _(ch):                                      # the front is the middle; two pale bars on each side of it
    out = stuff(ch, 72, 4, 0.08, 0.05)
    u, v = np.meshgrid((np.arange(ch.w) + 0.5) / ch.w, 1 - (np.arange(ch.h) + 0.5) / ch.h)
    x = np.abs(u - 0.5)
    k = ((x > 0.055) & (x < 0.17) & (np.abs(np.abs(v - 0.5) - 0.16) < 0.10)).astype(float)[..., None]
    out[..., :3] = out[..., :3] * (1 - k) + srgb('#a9aa9c') * k
    out[..., 3:] *= 1 - k
    out[..., :3] *= (1 - 0.6 * np.exp(-(x / 0.012) ** 2))[..., None]
    return out


# ---- Other armies ----
@chart('rough', 512, 384)
def _(ch):                                      # the Polish helmet's paint, mixed with sand
    out = stuff(ch, 91, 9, 0.10, 0.09, mean=0.80)
    v = 1 - (np.arange(ch.h) + 0.5) / ch.h
    out[..., :3] *= (0.86 + 0.14 * smooth(0.0, 0.5, v))[:, None, None]
    n = noise((ch.h, ch.w), 24, 92, 3)
    chip = np.clip(smooth(0.10, 0.34, n) * np.exp(-((v - 0.16) / 0.025) ** 2)[:, None] * 0.7, 0, 1)[..., None]
    lay(out, chip, srgb('#4a3f33'), 0.12)
    return np.clip(out, 0, 1)


def upper(ch, seed, pocket=None, closed='row', buttons=5, colour='#8c8f88', fall=1.0):
    """An upper body: pockets as (width, low, high, flap, pleat), closed by a row of buttons, a placket half way down, two rows, or crossed over."""
    c = Cloth(ch, CHEST_W, *UPPER_Z, seed=seed)
    drape(c, seed + 1, amount=fall)
    zs = np.linspace(1.085, 1.425, buttons)
    if closed == 'row':
        c.seam(0.012, 1.02, 0.012, 1.45, 1.8)
    elif closed == 'placket':                   # to pull over the head: closed below the breast
        c.patch(0.0, 1.235, 1.46, 0.045, 1.5)
        c.seam(0.018, 1.24, 0.018, 1.46, 1.4)
        zs = np.linspace(1.265, 1.435, buttons)
    elif closed == 'two rows':
        c.seam(0.085, 1.02, 0.070, 1.45, 2.2)
    elif closed == 'crossed':
        c.seam(0.055, 1.02, 0.060, 1.30, 2.2), c.seam(0.060, 1.30, -0.010, 1.43, 2.2)
        c.patch(0.075, 1.30, 1.42, 0.075, 1.6), c.patch(-0.075, 1.30, 1.42, 0.075, 1.6)
        zs = zs[:0]
    if pocket:
        wide, low, high, flap, pleat = pocket
        for s in (-1, 1):
            c.patch(s * 0.105, low, high, wide, 2.0)
            if pleat:
                c.fold(s * 0.105, low, s * 0.105, high - 0.03, 2.2, 0.010, False)
            c.patch(s * 0.105, high - 0.045, high + 0.010, wide + 0.007, 2.6, flap)
            c.button(s * 0.105, high - 0.032, colour=colour)
    for z in zs:
        for x in ((-0.055, 0.060) if closed == 'two rows' else (0,)):
            c.button(x, z, colour=colour)
    return c


def lower(ch, seed, z0=0.72, pocket=None, closed=True, colour='#8c8f88', fall=1.0, slit=False):
    """A skirt from z0 to the belt; pocket as (width, low, high, flap)."""
    c = Cloth(ch, SKIRT_W, z0, SKIRT_Z[1], seed=seed)
    r = np.random.default_rng(seed)
    for i in range(22):
        x = -0.56 + i / 22 * 1.16 + r.normal(0, 0.012)
        c.fold(x, 1.03, x * 1.02 + r.normal(0, 0.012), z0 + (1.03 - z0) * r.uniform(0.05, 0.55), fall * r.uniform(2, 6), r.uniform(0.010, 0.020))
    c.seam(-0.6, z0 + 0.015, 0.6, z0 + 0.015, 1.2)
    c.dark *= (0.86 + 0.14 * smooth(z0, z0 + 0.14, c.z)) * (1 - 0.35 * smooth(0.985, 1.03, c.z))
    if closed:
        c.seam(0.012, z0, 0.012, 1.04, 1.8)
        c.button(0, 0.985, colour=colour)
    if slit:
        c.seam(0.575, z0, 0.575, 0.90, 3, 0.005)
    if pocket:
        wide, low, high, flap = pocket
        for s in (-1, 1):
            c.patch(s * 0.165, low, high, wide, 2.6)
            c.patch(s * 0.165, high - 0.065, high + 0.010, wide + 0.007, 3.0, flap)
            c.button(s * 0.165, high - 0.050, colour=colour)
    return c


BRONZE = '#6e6a50'


@chart('polish_upper', 1024, 512)
def _(ch):                                      # field blouse wz. 36: four pockets with pointed flaps, a row of matt buttons
    return upper(ch, 101, (0.125, 1.170, 1.315, 0.010, True), buttons=6, colour=BRONZE).finish()


@chart('polish_skirt', 1024, 320)
def _(ch):
    return lower(ch, 102, pocket=(0.170, 0.775, 0.955, 0.010), colour=BRONZE, slit=True).finish()


@chart('soviet_upper', 1024, 512)
def _(ch):                                      # gymnastyorka of 1935: a shirt with a placket and two breast pockets
    return upper(ch, 103, (0.120, 1.180, 1.320, 0.012, False), 'placket', 3, BRONZE, 1.25).finish(1.1)


@chart('soviet_skirt', 1024, 320)
def _(ch):
    return lower(ch, 104, closed=False, fall=1.5).finish(1.1)


@chart('coat_upper', 768, 512)
def _(ch):                                      # a greatcoat with two rows of buttons
    return upper(ch, 105, None, 'two rows', 4, BRONZE, 0.8).finish(0.9, 0.07)


@chart('capote_upper', 768, 512)
def _(ch):                                      # the French greatcoat of 1938, with one row
    return upper(ch, 112, None, 'row', 5, BRONZE, 0.8).finish(0.9, 0.07)


@chart('coat_skirt', 1024, 512)
def _(ch):                                      # and its long skirt, slit behind
    return lower(ch, 106, 0.34, (0.180, 0.80, 0.93, 0.0), colour=BRONZE, fall=1.4, slit=True).finish(0.9, 0.07)


@chart('tank_upper', 768, 512)
def _(ch):                                      # the short black jacket of the armour, crossed over
    return upper(ch, 107, None, 'crossed', 1, '#2a2a2a').finish(1.1)


@chart('battle_upper', 768, 512)
def _(ch):                                      # British battledress blouse: buttons hidden, two pleated pockets
    return upper(ch, 108, (0.135, 1.150, 1.310, 0.0, True), buttons=0).finish(1.1)


@chart('quilt_upper', 768, 512)
def _(ch):                                      # the padded jacket: quilted from top to bottom
    c = upper(ch, 109, None, buttons=5, colour=BRONZE, fall=0.5)
    c.height += 5.0 * np.abs(np.sin(c.x / 0.045 * math.pi)) ** 0.6
    return c.finish(0.9)


@chart('quilt_skirt', 1024, 320)
def _(ch):
    c = lower(ch, 110, fall=0.4, colour=BRONZE)
    c.height += 5.0 * np.abs(np.sin(c.x / 0.045 * math.pi)) ** 0.6
    return c.finish(0.9)


@chart('patches', 256, 64)
def _(ch):                                      # a collar with a dark pointed patch at each end
    out = stuff(ch, 111, 4, 0.08, 0.05)
    u, v = np.meshgrid((np.arange(ch.w) + 0.5) / ch.w, 1 - (np.arange(ch.h) + 0.5) / ch.h)
    x = np.abs(u - 0.5)
    k = ((x > 0.03) & (x < 0.15 + 0.03 * np.abs(v - 0.5)) & (np.abs(v - 0.5) < 0.38)).astype(float)[..., None]
    out[..., :3] = out[..., :3] * (1 - k * 0.55)
    out[..., :3] *= (1 - 0.6 * np.exp(-(x / 0.012) ** 2))[..., None]
    return out


# ---- Civil clothes ----
def open_jacket(ch, seed, vest=False, tie='#3b3530', shirt_is='#c9c4b4', pockets=None, buttons=(1.06, 1.13, 1.20), metal='#3a332c'):
    """A man's jacket or waistcoat, open at the breast: shirt, tie, lapels."""
    c = Cloth(ch, CHEST_W, *UPPER_Z, seed=seed)
    drape(c, seed, amount=0.8)
    v = 0.085 * np.clip((c.z - 1.20) / 0.27, 0, 1)                      # half the opening
    shirt = smooth(0.002, -0.002, np.abs(c.x) - v)
    c.dark *= 1 - 0.40 * np.exp(-((np.abs(c.x) - v) / 0.004) ** 2) * (c.z > 1.20)
    if not vest:
        lap = np.abs(np.abs(c.x) - v - 0.040 * np.clip((c.z - 1.20) / 0.20, 0, 1))
        c.dark *= 1 - 0.30 * np.exp(-(lap / 0.003) ** 2) * (c.z > 1.21)
        if pockets:                             # an army's: two breast pockets with flaps
            wide, low, high = pockets
            for s in (-1, 1):
                c.patch(s * 0.112, low, high, wide, 2.0), c.fold(s * 0.112, low, s * 0.112, high - 0.03, 2.0, 0.009, False)
                c.patch(s * 0.112, high - 0.040, high + 0.010, wide + 0.006, 2.6, 0.010), c.button(s * 0.112, high - 0.028, colour=metal)
        else:
            c.patch(0.110, 1.275, 1.290, 0.090, 1.6)
        c.patch(0, 0.9, 0.91, 0.01, 0)
    c.stain(shirt, srgb(shirt_is))
    if tie:
        c.stain(smooth(0.002, -0.002, np.abs(c.x) - 0.018 + 0.05 * np.clip(1.46 - c.z, 0, 0.1)) * shirt * (c.z < 1.475), srgb(tie))
    for z in buttons if not vest else (1.05, 1.10, 1.15, 1.20):
        c.button(0.012, z, 0.008, metal)
    c.seam(0.012, 1.02, 0.012, 1.20, 1.6)
    return c


@chart('suit_upper', 768, 512)
def _(ch):
    return open_jacket(ch, 121).finish()


@chart('vest_upper', 768, 512)
def _(ch):                                      # a waistcoat over the shirt, no tie
    return open_jacket(ch, 122, True, None).finish()


@chart('italian_upper', 768, 512)
def _(ch):                                      # the Italian tunic: open, shirt and tie of its own grey green, two breast pockets, three buttons
    return open_jacket(ch, 141, tie='#565c4f', shirt_is='#7d8272', pockets=(0.105, 1.150, 1.275), metal='#77735f').finish()


@chart('blackshirt_upper', 640, 256)
def _(ch):                                      # the same tunic over a black shirt
    return open_jacket(ch, 143, tie='#1c1b1b', shirt_is='#292828', pockets=(0.105, 1.150, 1.275), metal='#77735f').finish()


@chart('officer_upper', 768, 320)
def _(ch):                                      # the officers' open tunic of the west: khaki shirt and tie, two breast pockets
    return open_jacket(ch, 142, tie='#5d5138', shirt_is='#998d6b', pockets=(0.110, 1.150, 1.290), metal='#8a7747').finish()


@chart('suit_skirt', 768, 320)
def _(ch):
    return lower(ch, 123, pocket=(0.150, 0.86, 0.95, 0.0), colour='#3a332c', fall=0.7, slit=True).finish()


@chart('blouse_upper', 768, 512)
def _(ch):                                      # a woman's blouse or a peasant's shirt
    return upper(ch, 124, None, 'placket', 3, '#8a8478', 1.3).finish(1.1)


@chart('dress_upper', 768, 512)
def _(ch):                                      # printed cotton: small pale dots in rows
    c = upper(ch, 125, None, 'row', 5, '#8a8478', 1.2)
    return np.clip(c.finish(1.0) * dots(c), 0, 1)


@chart('dress_skirt', 768, 512)
def _(ch):
    c = lower(ch, 126, 0.34, closed=False, fall=1.8)
    return np.clip(c.finish(1.0) * dots(c), 0, 1)


def dots(c):
    """A little lighter where the print is; multiplies the picture."""
    a, b = c.x / 0.040, c.z / 0.036
    k = np.hypot((a + 0.5 * (np.floor(b) % 2)) % 1 - 0.5, b % 1 - 0.5)
    out = np.ones((*c.z.shape, 4))
    out[..., :3] = (0.86 + 0.30 * smooth(0.24, 0.16, k))[..., None]
    return out


@chart('long_skirt', 768, 512)
def _(ch):                                      # wool, falling in folds from the waist
    return lower(ch, 127, 0.34, closed=False, fall=2.4).finish(1.15)


@chart('mono_upper', 768, 512)
def _(ch):                                      # an overall: buttoned from top to bottom, two breast pockets, loose
    c = upper(ch, 131, (0.115, 1.190, 1.310, 0.0, False), 'row', 6, '#5a564c', 1.4)
    c.seam(-0.6, 1.045, 0.6, 1.045, 2.0)
    return c.finish(1.15)


@chart('sailor_upper', 768, 512)
def _(ch):                                      # a blouse to pull over the head: open at the neck, the broad collar with its pale lines lying over shoulders and back
    c = upper(ch, 132, None, 'placket', 0, '#8a8478', 0.9)
    a = np.abs(c.x)
    vee = 0.075 * np.clip((c.z - 1.30) / 0.17, 0, 1)
    front = a - vee - 0.050 * np.clip((c.z - 1.28) / 0.10, 0, 1)        # how far outside the collar's edge, before
    collar = np.where(a < 0.235, np.maximum(front, 1.30 - c.z), np.maximum(1.285 - c.z, 0.265 - a))      # and behind: a square down to the shoulder blades
    c.dark *= 1 - 0.35 * np.exp(-(collar / 0.004) ** 2)
    c.stain(smooth(0.001, -0.001, collar) * 0.9, srgb('#2c3340'))
    for d in (0.012, 0.020):
        c.stain(np.exp(-((collar + d) / 0.0026) ** 2) * 0.9, srgb('#b9b8b0'))
    c.stain(smooth(0.002, -0.002, a - vee) * (c.z > 1.30), srgb('#c4c1b6'))
    knot = np.hypot(c.x / 0.022, (c.z - 1.285) / 0.030)
    c.stain(knot < 1, srgb('#23252a')), c.stain((a < 0.016) & (c.z < 1.285) & (c.z > 1.17), srgb('#23252a'))
    return c.finish(0.95, 0.04, usual=0.05)


@chart('hair', 256, 256)
def _(ch):
    return stuff(ch, 128, 6, 0.30, 0.05, (6, 0.8), mean=0.72)


@chart('straw', 256, 128)
def _(ch):
    out = stuff(ch, 129, 16, 0.16, 0.05, (0.5, 5), mean=0.78)
    return out


@chart('coat', 768, 512)
def _(ch):                                      # a horse's body: u round about from under the belly, v from the croup to the breast
    out = stuff(ch, 81, 5, 0.10, 0.03, (1.5, 1), mean=0.80)
    u = (np.arange(ch.w) + 0.5) / ch.w
    up = 0.5 - 0.5 * np.cos(u * TAU)                                    # 0 under the belly, 1 along the back
    n = noise((ch.h, ch.w), 4, 82, 3)
    out[..., :3] *= (0.72 + 0.30 * smooth(0.0, 0.55, up)[None] + 0.10 * n)[..., None]
    v = (1 - (np.arange(ch.h) + 0.5) / ch.h)[:, None]
    side = np.exp(-((up[None] - 0.5) / 0.28) ** 2)
    for at, wide in ((0.30, 0.025), (0.74, 0.022), (0.62, 0.02)):       # the lines of flank, shoulder and ribs
        out[..., :3] *= (1 - 0.16 * np.exp(-((v - at - 0.05 * (up[None] - 0.5)) / wide) ** 2) * side)[..., None]
    k = np.exp(-((up - 0.99) / 0.010) ** 2)
    out[..., :3] *= (1 - 0.25 * k)[None, :, None]
    out[..., :3] *= (1 + 0.16 * noise((ch.h, ch.w), 3, 87, 2) + 0.07 * noise((ch.h, ch.w), 13, 88, 2))[..., None]      # no coat is even
    lay(out, np.clip((smooth(0.34, 0.02, up)[None] + 0.35 * smooth(0.90, 1.0, up)[None]) * (0.6 + 0.8 * noise((ch.h, ch.w), 9, 89, 3)), 0, 1) * 0.30, srgb('#7a6a50'), 0.08)    # dust below and along the back
    return np.clip(out, 0, 1)


@chart('leg', 256, 768)
def _(ch):                                      # from the hoof (0) to the hip (1.30 m); u from behind
    out = stuff(ch, 83, 4, 0.12, 0.03, (1, 3), mean=0.80)
    z = (1 - (np.arange(ch.h) + 0.5) / ch.h)[:, None] * 1.30
    u = np.broadcast_to(((np.arange(ch.w) + 0.5) / ch.w)[None], (ch.h, ch.w))
    f = 0.5 - 0.5 * np.cos(u * TAU)
    out[..., :3] *= (1 - 0.18 * np.exp(-((f - 0.45) / 0.10) ** 2) * smooth(0.55, 0.45, z) * smooth(0.10, 0.18, z))[..., None]   # sinews
    out[..., :3] *= (1 - 0.15 * np.exp(-((z - 0.42) / 0.02) ** 2) - 0.20 * np.exp(-((z - 0.135) / 0.02) ** 2))[..., None]
    hoof = smooth(0.074, 0.066, z + 0.006 * np.cos(u * TAU))[..., None] * np.ones((1, ch.w, 1))
    out[..., :3] = out[..., :3] * (1 - hoof) + srgb('#4a4138') * hoof
    out[..., 3:] *= 1 - hoof
    lay(out, np.clip(smooth(0.45, 0.05, z + 0.12 * noise(u.shape, 5, 84)) * 0.35, 0, 1) * (1 - hoof[..., 0]), srgb('#6b5a42'), 0.05)
    return np.clip(out, 0, 1)


@chart('horsehead', 512, 384)
def _(ch):                                      # u round about from under the jaw, v from the poll to the muzzle
    out = stuff(ch, 85, 5, 0.08, 0.03, mean=0.80)
    v = (1 - (np.arange(ch.h) + 0.5) / ch.h)[:, None] * np.ones((1, ch.w))
    u = np.ones((ch.h, 1)) * ((np.arange(ch.w) + 0.5) / ch.w)[None]
    m = np.abs(u - 0.5)                         # 0 along the front of the face
    g = lambda x, s: np.exp(-(x / s) ** 2)
    out[..., :3] *= (1 - 0.35 * smooth(0.80, 0.98, v) - 0.22 * g(m - 0.30, 0.03) * g(v - 0.45, 0.25) - 0.25 * g(m - 0.17, 0.05) * g(v - 0.24, 0.07))[..., None]
    eye = ((m - 0.17) / 0.034) ** 2 + ((v - 0.255) / 0.036) ** 2
    k = smooth(1.3, 0.8, eye)[..., None]
    out[..., :3] = out[..., :3] * (1 - k) + srgb('#17110d') * k
    out[..., 3:] *= 1 - k
    nose = ((m - 0.115) / 0.028) ** 2 + ((v - 0.93) / 0.030) ** 2
    out[..., :3] *= (1 - 0.65 * smooth(1.4, 0.7, nose))[..., None]
    out[..., :3] *= (1 - 0.4 * g(m - 0.24, 0.10) * g(v - 0.955, 0.008))[..., None]
    return np.clip(out, 0, 1)


@chart('mane', 256, 256)
def _(ch):
    return stuff(ch, 86, 5, 0.40, 0.08, (5, 0.7), mean=0.74)


layout()


def fits():
    """How far down the picture is used."""
    return max(c.y + c.h for c in C.values()) / ATLAS


def picture():
    """The whole picture as rows of rgba, the top row first; rgb as light."""
    out = np.ones((ATLAS, ATLAS, 4), np.float32)
    out[..., :3] = 0.78                        # as light as cloth, so that small copies of the picture do not darken at the borders of the charts
    for name, f in JOBS:
        c = C[name]
        a = f(c)
        assert a.shape == (c.h, c.w, 4), (name, a.shape)
        out[c.y:c.y + c.h, c.x:c.x + c.w] = np.clip(a, 0, 1)
    return out


# Roughness and metal by chart; cloth is the rest
SURFACE = {'coat': (0.62, 0), 'leg': (0.68, 0), 'horsehead': (0.62, 0), 'head_soft': (0.62, 0), 'hair': (0.6, 0), 'mane': (0.7, 0), 'head': (0.62, 0), 'hand': (0.62, 0), 'leather': (0.70, 0), 'strap': (0.72, 0), 'pouch': (0.68, 0), 'boot': (0.68, 0), 'foot': (0.75, 0), 'helmet': (0.68, 0.1), 'rough': (0.90, 0.05), 'tin': (0.68, 0.1),
           'steel': (0.45, 0.75), 'wood': (0.55, 0)}


def atlas(folder, size=2048):
    """The two pictures of the shared atlas as the common exporter takes them: base (rgb) and surface (roughness, metal, shadow, mask), rows from below."""
    import os
    from common.finish import picture as save
    p, k = picture().astype(np.float32), ATLAS // size
    s = np.zeros_like(p)
    s[...] = (0.95, 0, 1, 0)
    for name, c in C.items():
        s[c.y:c.y + c.h, c.x:c.x + c.w, :2] = SURFACE.get(name, (0.95, 0))
    s[..., 3] = p[..., 3]
    small = lambda a: a.reshape(size, k, size, k, 4).mean((1, 3))
    p, s = small(p), small(s)
    c = p[..., :3]
    p[..., :3], p[..., 3] = np.where(c <= 0.0031308, c * 12.92, 1.055 * np.maximum(c, 1e-9) ** (1 / 2.4) - 0.055), 1
    out = [os.path.join(folder, f) for f in ('men.base.png', 'men.surface.png')]
    for f, a in zip(out, (p, s)):
        save(f, a[::-1])
    return out


def to_blender():
    import bpy
    p = picture()
    c = p[..., :3]
    p[..., :3] = np.where(c <= 0.0031308, c * 12.92, 1.055 * np.maximum(c, 1e-9) ** (1 / 2.4) - 0.055)
    im = bpy.data.images.new('men paint', ATLAS, ATLAS, alpha=True)
    im.alpha_mode = 'CHANNEL_PACKED'
    im.colorspace_settings.name = 'sRGB'
    im.pixels.foreach_set(p[::-1].astype(np.float32).ravel())
    im.pack()
    return im


# roughness, metal, and whether the colour changes from man to man
KINDS = {'cloth': (0.95, 0, 1), 'gear': (0.90, 0, 0), 'skin': (0.62, 0, 0), 'leather': (0.72, 0, 0), 'helmet': (0.72, 0, 0), 'steel': (0.42, 0.8, 0), 'wood': (0.55, 0, 0), 'horse': (0.65, 0, 1)}


def materials(im):
    import bpy
    out = {}
    for k, (rough, metal, mask) in KINDS.items():
        m = bpy.data.materials.new('men ' + k)
        m.use_nodes = True
        t = m.node_tree
        n, link = t.nodes, t.links.new
        bsdf = next(q for q in n if q.type == 'BSDF_PRINCIPLED')
        uv = n.new('ShaderNodeUVMap')
        uv.uv_map = 'paint'
        tex = n.new('ShaderNodeTexImage')
        tex.image = im
        link(uv.outputs['UV'], tex.inputs['Vector'])
        at = n.new('ShaderNodeVertexColor')
        at.layer_name = 'tint'
        a = n.new('ShaderNodeMix')
        a.data_type = 'RGBA'
        s = lambda name: [q for q in a.inputs if q.name == name and q.type == 'RGBA'][0]
        s('A').default_value = (1, 1, 1, 1)
        link(at.outputs['Color'], s('B')), link(tex.outputs['Alpha'], a.inputs[0])
        b = n.new('ShaderNodeMix')
        b.data_type, b.blend_type = 'RGBA', 'MULTIPLY'
        b.inputs[0].default_value = 1
        q = [i for i in b.inputs if i.type == 'RGBA']
        link(tex.outputs['Color'], q[0]), link([o for o in a.outputs if o.type == 'RGBA'][0], q[1])
        link([o for o in b.outputs if o.type == 'RGBA'][0], bsdf.inputs['Base Color'])
        bsdf.inputs['Roughness'].default_value, bsdf.inputs['Metallic'].default_value = rough, metal
        if mask:
            m['mask'] = 1
        out[k] = m
    return out
