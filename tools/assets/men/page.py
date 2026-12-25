"""One picture of 2048 x 2048 for the men of an army as one sees them from near by: colour, the way the surface faces, and what stuff it is.

Everything is worked out at twice that size and then made smaller. A Page is filled with charts (rectangles of it); what lies in a chart is a Sheet:
    rgb      colour as light, already that of this army
    height   millimetres the surface stands out, for seams, pockets, buckles, creases
    turn     two numbers a texel, how the finer shape behind it leans: from clothes that were let fall (tailor.py), from faces
    rough    what stuff it is, as shaders/models_light.glsl reads it: STEEL .. WOOL
The surface map holds the lean of both together, x along u in r (and g, b), y down the picture in a."""
import math
import numpy as np
from kit import Chart, smooth, srgb, TAU
from paint import noise, blur

SIDE, FINE = 2048, 2
STEEL, SKIN, LEATHER, PAINT, CANVAS, WOOL = 0.36, 0.55, 0.68, 0.76, 0.83, 0.94


class Place(Chart):
    """A chart of this page. kit.Chart counts in texels of a picture of 4096, which is what we work at too."""


class Sheet:
    """What is painted into one chart; x to the right and z up in metres, `wide` and `high` of them."""
    def __init__(self, w, h, wide, high, rgb=(0.3, 0.3, 0.3), rough=WOOL, seed=1, x0=None, z0=0.0):
        self.w, self.h, self.wide, self.high, self.seed = w, h, wide, high, seed
        self.x0 = -wide / 2 if x0 is None else x0
        self.z0 = z0
        self.x = np.broadcast_to((self.x0 + (np.arange(w) + 0.5) / w * wide)[None], (h, w))
        self.z = np.broadcast_to((z0 + high * (1 - (np.arange(h) + 0.5) / h))[:, None], (h, w))
        self.rgb = np.ones((h, w, 3)) * np.asarray(rgb, float)
        self.rough = np.full((h, w), float(rough))
        self.height, self.turn = np.zeros((h, w)), np.zeros((h, w, 2))
        self.px = h / high                      # texels a metre
        self.hollow = 1.0                       # how much hollows darken

    # ---- drawing in metres
    def line(self, x0, z0, x1, z1):
        dx, dz = x1 - x0, z1 - z0
        t = np.clip(((self.x - x0) * dx + (self.z - z0) * dz) / (dx * dx + dz * dz + 1e-12), 0, 1)
        return np.hypot(self.x - x0 - t * dx, self.z - z0 - t * dz), t

    def seam(self, x0, z0, x1, z1, deep=0.8, wide=0.0022, lap=0.0):
        """A seam; lap: one side lies on the other, millimetres."""
        d, t = self.line(x0, z0, x1, z1)
        self.height -= deep * np.exp(-(d / wide) ** 2)
        self.rgb *= 1 - 0.16 * np.exp(-(d / (wide * 1.3)) ** 2)[..., None]
        if lap:
            side = (self.x - x0) * (z1 - z0) - (self.z - z0) * (x1 - x0)
            self.height += lap * smooth(-0.002, 0.002, side / math.hypot(x1 - x0, z1 - z0)) * np.exp(-(d / 0.03) ** 2)

    def stitch(self, x0, z0, x1, z1):
        d, t = self.line(x0, z0, x1, z1)
        n = math.hypot(x1 - x0, z1 - z0) / 0.004
        k = np.exp(-(d / 0.0012) ** 2) * (0.5 + 0.5 * np.cos(t * n * TAU))
        self.height -= 0.35 * k
        self.rgb *= 1 - 0.10 * k[..., None]

    def shape(self, d, high, edge=0.0016, shade=0.45, rgb=None, much=1.0, rough=None, bulge=0.0):
        """Something lying on it; d: metres outside its outline (inside less than nothing)."""
        k = smooth(edge, -edge, d)
        self.height += high * k + bulge * k * smooth(0.0, 0.02, -d)
        self.rgb *= 1 - shade * np.exp(-((d - edge * 1.1) / (edge * 1.6)) ** 2)[..., None]
        if rgb is not None:
            self.rgb = self.rgb * (1 - k[..., None] * much) + np.asarray(rgb) * k[..., None] * much
        if rough is not None:
            self.rough = self.rough * (1 - k) + rough * k
        return d

    def box(self, x, z0, z1, wide, corner=0.008, scallop=0.0, lean=0.0):
        """How far outside a pocket: rounded corners; its lower edge a flap's, drawn down to a point in the middle by `scallop`."""
        a = np.abs(self.x - x - lean * (self.z - z1)) / (wide / 2)
        low = z0 + scallop * (0.55 - np.cos(np.clip(a, 0, 1) * math.pi * 2) * 0.45 if scallop else 0)
        dx, dz = np.abs(self.x - x - lean * (self.z - z1)) - wide / 2 + corner, np.maximum(low - self.z, self.z - z1) + corner
        return np.hypot(np.maximum(dx, 0), np.maximum(dz, 0)) + np.minimum(np.maximum(dx, dz), 0) - corner

    def disc(self, x, z, r):
        return np.hypot(self.x - x, self.z - z) - r

    def button(self, x, z, r=0.0095, rgb='#7d8078', rough=PAINT, high=2.4):
        d = self.disc(x, z, r)
        self.shape(d, high, 0.0012, 0.5, srgb(rgb), 1.0, rough)
        self.height -= 1.2 * smooth(r * 0.75, r * 0.4, d + r)       # hollow in the middle
        self.height -= 1.0 * np.exp(-((d - 0.006) / 0.006) ** 2)    # drawn into the cloth

    def lay(self, k, rgb, rough=None):
        """A thin coat of something else: dust, mud, rust; k: how much of it."""
        k = np.clip(k, 0, 1)
        self.rgb = self.rgb * (1 - k[..., None]) + np.asarray(rgb) * k[..., None]
        if rough is not None:
            self.rough = self.rough * (1 - k) + rough * k

    def noise(self, metres, seed, octaves=4, stretch=(1, 1)):
        """Soft noise in -1..1 with lumps so many metres across."""
        return noise((self.h, self.w), 1, self.seed * 131 + seed, octaves, (max(2, self.wide / metres * stretch[0]), max(2, self.high / metres * stretch[1])))

    def weave(self, much=0.05, twill=True):
        """Threads and nap: finer than a texel mostly, so a grain with a slant in it."""
        r = np.random.default_rng(self.seed + 9)
        g = blur(r.normal(0, 1, (self.h, self.w)), 1) * 2.2
        if twill:
            g = 0.7 * g + 0.45 * np.sin((self.x + self.z) * TAU / 0.0052)
        self.rgb *= (1 + much * g)[..., None]
        self.height += 0.10 * g

    def wear(self, much=0.10):
        """No cloth is one colour: sun, sweat and rain."""
        a, b = self.noise(0.22, 3), self.noise(0.035, 4)
        self.rgb *= (1 + much * a + much * 0.55 * b)[..., None]
        self.rgb *= 1 + 0.05 * self.noise(0.30, 5)[..., None] * np.array([1.0, 0.1, -0.9])

    # ---- the end of it
    def lean(self):
        """The slope of the surface, x to the right and y down, as the shader wants it."""
        h = blur(self.height, 1, False) * 0.5 + self.height * 0.5
        gx = np.gradient(h, axis=1) * (self.w / self.wide) / 1000
        gy = np.gradient(h, axis=0) * (self.h / self.high) / 1000
        z = np.sqrt(np.maximum(0.05, 1 - (self.turn ** 2).sum(-1)))
        nx, ny = self.turn[..., 0] / z - gx, self.turn[..., 1] / z - gy
        l = np.sqrt(1 + nx * nx + ny * ny)
        return np.stack([nx / l, ny / l], -1)

    def colour(self):
        h, p = self.height, self.px
        d = np.clip((h - blur(h, max(1, p * 0.006), False)) * 0.09, -0.35, 0.12) + np.clip((h - blur(h, max(1, p * 0.0022), False)) * 0.10, -0.30, 0.12)
        return np.clip(self.rgb * (1 + self.hollow * d)[..., None], 0.002, 1)


class Page:
    def __init__(self):
        n = SIDE * FINE
        self.n, self.charts, self.sheets = n, {}, {}
        self.nominal = {}                       # the colour each chart has as it is painted; what is to look otherwise gets a tint against that
        self.rows, self.low = [], 0

    def want(self, name, w, h):
        self.charts[name] = Place(0, 0, int(w) // 4 * 4, int(h) // 4 * 4)
        return self.charts[name]

    def layout(self):
        """Into rows, the highest first; a row's place above lower ones is used again."""
        shelves, low, gap = [], 0, 8
        up = lambda v: -(-v // 32) * 32         # on a raster: then the same face gives the same blocks on every page, and the pack is smaller
        for name in sorted(self.charts, key=lambda k: (-self.charts[k].h, -self.charts[k].w, k)):
            c = self.charts[name]
            for s in shelves:                   # a shelf: [y, height, [columns of (x, width, filled down to)]]
                col = next((q for q in s[2] if q[1] == c.w and q[2] + c.h <= s[0] + s[1]), None) or next((q for q in s[2] if q[1] >= c.w and q[2] + c.h <= s[0] + s[1]), None)
                if col:
                    c.x, c.y = col[0], col[2]
                    col[2] += up(c.h + gap)
                    break
                x = up(s[2][-1][0] + s[2][-1][1] + gap) if s[2] else 0
                if x + c.w <= self.n and c.h <= s[1]:
                    c.x, c.y = x, s[0]
                    s[2].append([x, c.w, s[0] + up(c.h + gap)])
                    break
            else:
                shelves.append([low, c.h, [[0, c.w, low + up(c.h + gap)]]])
                c.x, c.y = 0, low
                low += up(c.h + gap)
        self.used = low - gap
        return low - gap <= self.n

    def sheet(self, name, wide, high, **more):
        c = self.charts[name]
        self.sheets[name] = Sheet(c.w, c.h, wide, high, **more)
        self.nominal.setdefault(name, np.asarray(more.get('rgb', (0.3, 0.3, 0.3)), float))
        return self.sheets[name]

    def pictures(self):
        """Base (sRGB, roughness in alpha) and surface, rows from the top, 2048 x 2048 x 4, floats 0..1."""
        n = self.n
        rgb, rough, lean = np.full((n, n, 3), 0.12, np.float32), np.full((n, n), WOOL, np.float32), np.zeros((n, n, 2), np.float32)
        for name, s in self.sheets.items():
            c = self.charts[name]
            e = 4
            at = np.s_[max(0, c.y - e):c.y + c.h + e, max(0, c.x - e):c.x + c.w + e]
            pad = lambda a: np.pad(a, [(min(e, c.y), e), (min(e, c.x), e)] + [(0, 0)] * (a.ndim - 2), mode='edge')[:rgb[at].shape[0], :rgb[at].shape[1]]
            rgb[at], rough[at], lean[at] = pad(s.colour()), pad(s.rough), pad(s.lean())
        k = FINE
        small = lambda a: a.reshape(SIDE, k, SIDE, k, -1).mean((1, 3))
        rgb, rough, lean = small(rgb), small(rough[..., None]), small(lean)
        rgb = np.where(rgb <= 0.0031308, rgb * 12.92, 1.055 * np.maximum(rgb, 1e-9) ** (1 / 2.4) - 0.055)
        x, y = lean[..., :1] * 0.5 + 0.5, lean[..., 1:] * 0.5 + 0.5
        return np.concatenate([rgb, rough], -1), np.concatenate([x, x, x, y], -1)


def raster(uv, w, h, *what):
    """Draws triangles over a chart of w x h texels. uv: (n, 3, 2) in 0..1, v up; what: (n, 3, k) values at the corners. Returns the pictures and what is covered, a
    few texels spread beyond the borders."""
    out = [np.zeros((h, w, a.shape[2]), np.float32) for a in what]
    have = np.zeros((h, w), bool)
    q = np.stack([uv[..., 0] * w, (1 - uv[..., 1]) * h], -1)
    lo, hi = np.maximum(np.floor(q.min(1) - 0.5), 0).astype(int), np.minimum(np.ceil(q.max(1) + 0.5), [w, h]).astype(int)
    det = (q[:, 1, 0] - q[:, 0, 0]) * (q[:, 2, 1] - q[:, 0, 1]) - (q[:, 1, 1] - q[:, 0, 1]) * (q[:, 2, 0] - q[:, 0, 0])
    for i in np.nonzero((np.abs(det) > 1e-9) & (hi > lo).all(1))[0]:
        (x0, y0), (x1, y1) = lo[i], hi[i]
        X, Y = np.arange(x0, x1) + 0.5, (np.arange(y0, y1) + 0.5)[:, None]
        a, b, c = q[i]
        v = ((X - a[0]) * (c[1] - a[1]) - (Y - a[1]) * (c[0] - a[0])) / det[i]
        t = ((b[0] - a[0]) * (Y - a[1]) - (b[1] - a[1]) * (X - a[0])) / det[i]
        u = 1 - v - t
        k = (u >= -0.02) & (v >= -0.02) & (t >= -0.02)
        if k.any():
            have[y0:y1, x0:x1][k] = True
            for o, z in zip(out, what):
                o[y0:y1, x0:x1][k] = u[k][:, None] * z[i, 0] + v[k][:, None] * z[i, 1] + t[k][:, None] * z[i, 2]
    full = have.copy()
    for _ in range(12):                         # beyond the border as at it
        n = sum(np.roll(full, s, a).astype(np.float32) for s, a in ((1, 0), (-1, 0), (1, 1), (-1, 1)))
        new = ~full & (n > 0)
        for o in out:
            s = sum(np.roll(np.where(full[..., None], o, 0), d, a) for d, a in ((1, 0), (-1, 0), (1, 1), (-1, 1)))
            o[new] = s[new] / n[new][:, None]
        full |= new
    for o in out:
        o[~full] = o[have].mean(0) if have.any() else 0
    return out, have


def leaning(p, n, uv, f, w, h, fine_n):
    """Between a coarse mesh (triangles f of places p, smooth normals n, places uv (t, 3, 2) on the chart) and the finer surface's normals there
    (picture fine_n): the two numbers of the surface map. The same sum the shader does."""
    e1, e2 = p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]]
    q = np.stack([uv[..., 0], -uv[..., 1]], -1)     # down the picture
    d1, d2 = q[:, 1] - q[:, 0], q[:, 2] - q[:, 0]
    det = d1[:, 0] * d2[:, 1] - d1[:, 1] * d2[:, 0]
    s = np.where(det < 0, -1.0, 1.0)[:, None]
    t, u = (e1 * d2[:, 1:2] - e2 * d1[:, 1:2]) * s, (e2 * d1[:, 0:1] - e1 * d2[:, 0:1]) * s
    corner = lambda a: np.repeat(a[:, None], 3, 1)
    (nn, tt, uu), have = raster(uv, w, h, n if n.ndim == 3 else n[f], corner(t), corner(u))
    nn /= np.linalg.norm(nn, axis=-1, keepdims=True) + 1e-9
    tt -= nn * (nn * tt).sum(-1, keepdims=True)
    uu -= nn * (nn * uu).sum(-1, keepdims=True)
    k = 1 / np.sqrt(np.maximum(np.maximum((tt ** 2).sum(-1), (uu ** 2).sum(-1)), 1e-20))[..., None]
    tt, uu = tt * k, uu * k
    # fine = tt x + uu y + nn z, solved in the plane of tt and uu
    a, b, c = (tt * tt).sum(-1), (tt * uu).sum(-1), (uu * uu).sum(-1)
    fine_n = fine_n / (np.linalg.norm(fine_n, axis=-1, keepdims=True) + 1e-9)
    r, s = (fine_n * tt).sum(-1), (fine_n * uu).sum(-1)
    det = np.maximum(a * c - b * b, 1e-4)
    x, y = (r * c - s * b) / det, (s * a - r * b) / det
    l = np.sqrt(np.maximum(1, (x * x + y * y) / 0.85))
    return np.stack([x / l, y / l], -1) * have[..., None]
