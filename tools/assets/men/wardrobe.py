"""Dresses the men of dress.py and civil.py anew, for a look from near by: the same tables of who wears what, over a body that was moulded and clothes that were let fall.

A Wardrobe is one page of 2048 x 2048 (page.py) with the cloth, skins, leather and steel of one army or kind of people, and the shapes cut to it. While a man is dressed, the
functions of body.py and gear.py that draw him are changed for the finer ones here (`worn_by`), so that dress.py need not know. Tints are those of dress.py: 1 is what the old picture
showed at a lightness of 0.8; at the end each is reckoned against the colour its chart has on the page (`Page.nominal`)."""
import contextlib, glob, hashlib, math, os, sys, zlib
import numpy as np
import kit
from kit import Mesh, V, unit, smooth, ring, loft, path, tube, box, ribbon, srgb, TAU
from near import *
from skel import *
import body as b                                # after the stars, which have a g and a b of their own
import gear as g
import arms, civil, cuts, dress, faces, paint, tailor

BRIGHT = 1.5                                    # what a tint of 1 in the file means, for what is lighter than the page: also in shaders/models_light.glsl
LIMIT = (9950, 2790, 725)                       # triangles of the levels made here
STOUT = (0.0, 0.006, -0.005, 0.003, 0.009, -0.003)
REGION = {'north': dict(faces=faces.EUROPE, skins=('fair', 'weathered', 'old')), 'south': dict(faces=faces.EUROPE, skins=('olive', 'southern', 'old'))}
old = lambda t: np.asarray(t, float) * 0.8      # a tint of dress.py as the colour it means


class Wardrobe:
    """looks: names of dress.LOOKS; main: the table of the dress that gives the page its colours."""
    def __init__(self, looks, main, region='north', more_skins=(), stuffs=(), own_skins=None):
        self.looks_, self.main = looks, main
        self.skins = own_skins or tuple(REGION[region]['skins']) + tuple(more_skins)
        self.faces = tuple(REGION[region]['faces'])
        want = {}                               # the garments and cuts these men need, with the colour most of them have
        for n in looks:
            for f in dress.LOOKS[n]:
                for key, tint in self.needs(f):
                    want.setdefault(key, []).append(tuple(np.round(tint, 4)))
        self.colour = {k: np.array(max(set(v), key=v.count)) * 0.8 for k, v in want.items()}
        self.charts_of(want, stuffs)
        self.worn, self.neck = {}, {}
        for (shape, cut), a in self.garments.items():
            if shape[:4] in ('jack', 'coat', 'sack'):
                if shape not in self.worn:
                    self.worn[shape], self.neck[shape] = girdle(a.fine_p, a.d['w']), neckline(a)
            elif shape == 'trousers':
                a.tuck()
            elif shape == 'skirt_w' and shape not in self.worn:
                self.worn[shape] = girdle(a.fine_p, a.d['w'], 0.36, 1.05)
        self.thinned, self.cut_, self.now = {}, {}, None

    def once(self, key, make, tint):
        """A shape that several men share, in the colour of this one."""
        if key not in self.cut_:
            self.cut_[key] = make()
        t = self.cut_[key]
        return Skin(t.p, t.f, t.uv, (t.b0, t.b1, t.s), t.kind, tint)

    # ---- what they need
    @staticmethod
    def garment(upper, skirt, hem):
        return ('coat' if skirt and hem < 0.6 else 'jacket'), f'{upper}/{skirt or ""}'

    @staticmethod
    def civil(shape, low, she):
        """A jacket without a belt hangs otherwise."""
        return shape + '_w' if she else {'jacket': 'sack', 'coat': 'sackcoat'}[shape] if low else shape

    def needs(self, f):
        d = getattr(f, 'who', None)
        if d is not None:                       # civil.person()
            she = 'skirt' in d
            chart, low, tint, cut = d['top']
            shape, key = self.garment(chart, low, cut.get('hem', 0.735))
            yield (self.civil(shape, low, she), key), tint
            if she:
                yield ('skirt_w', d['skirt'][2]), d['skirt'][0]
            else:
                yield ('trousers' if d.get('tall') else 'long', ''), d['legs']
            return
        d = f.how['d']
        yield self.garment(d['upper'], d['skirt'], d.get('cut', {}).get('hem', 0.735)), d['coat']
        yield (('trousers' if d['boots'][0] != 'low' else 'long'), ''), d['legs']

    STUFFS = dict(leather=(256, 256), canvas=(352, 352), wood=(768, 224), steel=(288, 288), strap=(96, 512), belt=(1024, 64), shaft=(576, 512), foot=(416, 416), sole=(512, 48), helmet=(896, 368), collar=(576, 208), cloth=(256, 256), plain=(32, 32),
                  pouch=(320, 208), bag=(384, 320), felt=(320, 224), cup=(224, 80), tin=(544, 384), messtin=(448, 224), roll=(640, 384), spadecase=(288, 288), straps=(112, 288), bayonet=(96, 352), hide=(352, 320), puttee=(576, 480), hair=(192, 192),
                  rough=(16, 16), straw=(16, 16), kerchief=(16, 16), long_skirt=(16, 16), dress_skirt=(16, 16))

    def charts_of(self, want, stuffs):
        """The largest scale at which everything has room."""
        def filled(px, make):
            page = Page()
            self.garments = {k: make(k, page, px) for k in sorted(want)}
            self.bodies = Bodies(page, self.skins, px > 1250)
            for n, (w, h) in {**self.STUFFS, **dict(stuffs)}.items():
                page.want(n, w, h)
            return page
        for px in range(1500, 400, -50):
            if filled(px, lambda k, page, px: Garment.wants(k[0], page, k[1], px)).layout():
                page = filled(px, lambda k, page, px: Garment(k[0], page, k[1], px))
                page.layout()
                self.page, self.C, self.px = page, page.charts, px
                return
        raise SystemExit('the page is full')

    # ---- painting
    PAINT = 2                                   # goes up when what is painted here, in near.py or in armies.py changes

    def pictures(self, name):
        """The page's two pictures; painted once and kept until something they come from changes."""
        here = os.path.dirname(os.path.abspath(__file__))
        h = hashlib.md5()
        for f in [os.path.join(here, 'sewn', n + '.npz') for n in sorted({k[0] for k in self.garments})] + [os.path.join(here, f) for f in ('page.py', 'faces.py', 'cuts.py')]:
            h.update(open(f, 'rb').read())
        h.update(repr(self.PAINT).encode())
        h.update(repr((name, sorted((k, c.x, c.y, c.w, c.h) for k, c in self.C.items()), sorted((k, tuple(np.round(v, 4))) for k, v in self.colour.items()))).encode())
        f = self.kept = os.path.join(here, '..', '..', '..', 'out', 'near', f'{name}-{h.hexdigest()[:12]}.npz')
        if not os.path.exists(f):
            self.paint()
            base, surface = self.page.pictures()
            os.makedirs(os.path.dirname(f), exist_ok=True)
            for old_ in glob.glob(os.path.join(os.path.dirname(f), f'{name}-????????????.npz')):
                os.remove(old_)
            np.savez(f[:-4] + '.part.npz', base=base.astype(np.float16), surface=surface.astype(np.float16), **{'n_' + k: v for k, v in self.page.nominal.items()})
            os.replace(f[:-4] + '.part.npz', f)
        d = np.load(f)
        self.page.nominal = {k[2:]: d[k] for k in d.files if k.startswith('n_')}
        return d['base'].astype(np.float32), d['surface'].astype(np.float32)

    def paint(self):
        P, M = self.page, self.main
        P.nominal['eye'], P.nominal['plain'] = V(0.72, 0.72, 0.72), V(0.8, 0.8, 0.8)
        self.bodies.paint()
        P.nominal['hand'] = V(0.370, 0.225, 0.155)
        for n, (key, a) in enumerate(self.garments.items()):
            shape, cut = key
            s = a.sheets(self.colour[key], 420 + 20 * n)
            if shape == 'skirt_w':
                cuts.LOWER[cut](s[0], s[1], self)
            elif shape[:4] in ('jack', 'coat', 'sack'):
                up, _, low = cut.partition('/')
                cuts.UPPER[up](s[0], s[1], s[2:6], self)
                if low:
                    cuts.LOWER[low](s[6], s[7], self)
            else:
                self.legs(s, shape)
        self.stuffs(old(M['leather']), old(M['canvas']), old(M['tin']), old(M['felt']))
        self.own()

    def own(self):
        """What an army has for itself."""

    def legs(self, sheets, shape):
        dust = cuts.DUST
        for i, t in enumerate(sheets):
            if i in (0, 2):
                t.lay(np.exp(-((t.z - 0.50) / 0.075) ** 2) * np.clip(0.45 + 0.6 * t.noise(0.04, 34), 0, 0.85) * 0.6, dust * 0.85)
            t.lay(smooth(0.62, 0.40, t.z + 0.08 * t.noise(0.06, 35)) * 0.28 if shape == 'trousers' else smooth(0.36, 0.10, t.z + 0.08 * t.noise(0.06, 35)) * 0.45, dust * 0.9)

    HELMETS = ('stahlhelm', 'm18', 'adrian', 'ssh36', 'mk1', 'm27', 'm33', 'vz32', 'm26')

    def stuffs(self, leather, canvas, tin, felt, wood=srgb('#5c4433'), steel=srgb('#4a4c4f'), dirt=V(0.150, 0.118, 0.078)):
        P, M = self.page, self.main
        dust = cuts.DUST
        boot = old(M['boots'][1])
        s = P.sheet('leather', 0.18, 0.18, rgb=leather, rough=LEATHER, seed=401)
        self.hide(s)
        s = P.sheet('strap', 0.030, 0.42, rgb=leather, rough=LEATHER, seed=402)
        self.hide(s)
        s.height -= 0.5 * np.exp(-(np.abs(np.abs(s.x) - 0.0125) / 0.0010) ** 2)
        s.rgb *= (1 - 0.35 * smooth(0.0125, 0.015, np.abs(s.x)))[..., None]
        s = P.sheet('belt', 0.95, 0.048, rgb=old(M['belt'][0]) if M.get('belt') else leather, rough=LEATHER, seed=403)
        self.hide(s), s.stitch(-0.5, 0.005, 0.5, 0.005), s.stitch(-0.5, 0.043, 0.5, 0.043)
        s = P.sheet('canvas', 0.30, 0.30, rgb=canvas, rough=CANVAS, seed=404)
        s.wear(0.12), s.weave(0.09, False)
        s.height += 0.9 * s.noise(0.05, 7, 3)
        s = P.sheet('cloth', 0.20, 0.20, rgb=old(M['coat']), rough=WOOL, seed=405)
        s.wear(), s.weave()
        for n in ('kerchief', 'long_skirt', 'dress_skirt', 'rough', 'straw'):
            if n not in P.sheets:
                P.sheet(n, 0.05, 0.05, rgb=V(0.3, 0.3, 0.3), rough=PAINT if n == 'rough' else WOOL, seed=12)
        P.sheet('plain', 0.02, 0.02, rgb=V(0.8, 0.8, 0.8), rough=WOOL, seed=406)
        s = P.sheet('wood', 0.75, 0.16, rgb=wood, rough=0.62, seed=407)
        n = s.noise(0.010, 3, 4, (0.05, 2.2)) + 0.5 * s.noise(0.05, 4, 3, (0.12, 1.5))
        s.rgb *= (1 + 0.30 * n)[..., None]
        s.lay(np.clip(0.35 * s.noise(0.06, 5) + 0.05, 0, 0.35), V(0.035, 0.022, 0.014))
        s.height += 0.12 * n
        r = np.random.default_rng(9)
        for _ in range(26):                     # knocks
            x, z = r.uniform(-0.37, 0.37), r.uniform(0.01, 0.15)
            s.shape(s.line(x, z, x + r.normal(0, 0.012), z + r.normal(0, 0.004))[0] - 0.0006, -0.4, 0.0006, 0.2, wood * r.uniform(0.6, 1.7), 0.7)
        s = P.sheet('steel', 0.20, 0.20, rgb=steel, rough=STEEL, seed=408)
        s.rgb *= (1 + 0.22 * s.noise(0.02, 3) + 0.12 * s.noise(0.004, 4))[..., None]
        s.lay(np.clip(s.noise(0.015, 5) * 1.6 - 0.75, 0, 0.6), V(0.115, 0.060, 0.032), 0.70)
        s.rough += 0.05 * np.clip(s.noise(0.01, 6), -1, 1)
        s = P.sheet('hair', 0.10, 0.10, rgb=V(0.10, 0.065, 0.040), rough=CANVAS, seed=420)
        n = s.noise(0.004, 3, 4, (3.0, 0.25))
        s.rgb *= (1 + 0.55 * n)[..., None]
        s.height += 0.8 * n
        # Boots: dull, creased at the ankle and across the toes, earth to the ankle
        s = P.sheet('shaft', 0.36, 0.42, rgb=boot, rough=LEATHER, seed=409)
        self.hide(s, 1.3)
        r = np.random.default_rng(409)
        for z, high, n in ((0.055, 1.6, 9), (0.095, 2.6, 13), (0.135, 2.8, 13), (0.18, 1.8, 9), (0.24, 1.0, 6)):
            for _ in range(n):
                x, zz, l, lean = r.uniform(-0.18, 0.18), z + r.normal(0, 0.010), r.uniform(0.018, 0.045), r.normal(0, 0.25)
                for o in (-0.36, 0, 0.36):
                    d, t = s.line(x - l + o, zz - l * lean, x + l + o, zz + l * lean)
                    s.height += high * r.uniform(0.5, 1) * np.exp(-(d / 0.0055) ** 2) * np.sin(np.clip(t, 0.02, 0.98) * math.pi) ** 0.7
        for x in (-0.09, 0.09):
            s.seam(x, 0.0, x, 0.42, 0.9, 0.0025, 0.6), s.stitch(x + 0.004, 0, x + 0.004, 0.42)
        s.seam(-0.2, 0.392, 0.2, 0.392, 0.5)
        s.lay(np.clip(smooth(0.20, 0.02, s.z + 0.10 * s.noise(0.05, 7)) * (0.55 + 0.7 * s.noise(0.016, 8)), 0, 1) * 0.75, dirt, 0.9)
        s.lay(np.clip(0.06 + 0.25 * s.noise(0.10, 9), 0, 0.25), dirt, 0.75)
        wrap = old(M['boots'][2]) if M['boots'][2] is not None else canvas
        s = P.sheet('puttee', 0.34, 0.42, rgb=wrap, rough=WOOL, seed=421)       # wound from the ankle to the knee
        s.wear(0.10), s.weave(0.06)
        turn = (s.z + s.x / 0.34 * 0.043) / 0.043 + 0.05 * s.noise(0.08, 5)
        f = turn - np.floor(turn)
        s.height += 2.6 * f + 0.8 * s.noise(0.03, 6)
        s.rgb *= (1 - 0.42 * np.exp(-(f / 0.09) ** 2) + 0.06 * f)[..., None]
        s.lay(np.clip(smooth(0.22, 0.03, s.z + 0.10 * s.noise(0.05, 7)) * (0.55 + 0.6 * s.noise(0.016, 8)), 0, 1) * 0.6, dirt, 0.93)
        s = P.sheet('foot', 0.30, 0.29, rgb=boot, rough=LEATHER, seed=410)      # u round about from under the sole, v from heel to toe
        self.hide(s, 1.2)
        top = np.abs(s.x) / 0.15                # 0 along the instep, 1 under the sole
        for z, k in ((0.168, 2.4), (0.180, 2.8), (0.193, 2.2), (0.205, 1.2)):
            s.height -= k * np.exp(-((s.z - z - 0.012 * top ** 2 - 0.0025 * np.sin(s.x * 60 + z * 90)) / 0.0024) ** 2) * smooth(0.85, 0.5, top)
        s.height += 1.4 * smooth(0.075, 0.068, s.z) * smooth(0.8, 0.6, top) + 1.0 * smooth(0.225, 0.229, s.z)       # the counter at the heel, the edge of the toe cap
        s.lay(np.clip(smooth(0.25, 0.80, top + 0.35 * s.noise(0.03, 5)) * (0.75 + 0.5 * s.noise(0.012, 6)), 0, 1) * 0.8, dirt * 0.75, 0.92), s.lay(np.clip(0.06 + 0.3 * s.noise(0.05, 7), 0, 0.3), dirt * 0.8, 0.75)
        s = P.sheet('sole', 0.62, 0.026, rgb=V(0.050, 0.036, 0.026), rough=0.8, seed=411)
        s.lay(np.clip(0.30 + 0.5 * s.noise(0.02, 3), 0, 0.7) * smooth(0.017, 0.012, s.z), dirt * 0.7, 0.92)
        s.rgb *= (1 - 0.6 * smooth(0.012, 0.017, s.z))[..., None]
        # Leather boxes: a flap, a strap and a stud; u from the inside over the right and the front to the left
        s = P.sheet('pouch', 0.170, 0.092, rgb=leather, rough=LEATHER, seed=462, z0=-0.092)
        self.hide(s, 1.2)
        edge = s.z + 0.030 + 0.010 * np.cos(np.clip(s.x / 0.026, -1, 1) * math.pi)
        s.shape(np.abs(edge) - 0.0004, -0.8, 0.0009, 0.5)
        s.height += 1.4 * smooth(-0.001, 0.001, edge)
        s.shape(np.maximum(np.abs(s.x) - 0.0065, np.abs(s.z + 0.045) - 0.030), 1.3, 0.0009, 0.4)
        s.shape(s.disc(0, -0.060, 0.0036), 2.0, 0.0007, 0.4, V(0.30, 0.29, 0.26), 0.9, 0.42)
        # A bag of canvas: a flap, two straps with buttons
        s = P.sheet('bag', 0.56, 0.24, rgb=canvas, rough=CANVAS, seed=463, z0=-0.24)
        s.wear(0.12), s.weave(0.08, False)
        s.height += 1.6 * s.noise(0.07, 7, 2)
        flap = -0.095 - 0.012 * np.cos(np.clip(s.x / 0.11, -1.2, 1.2) * math.pi)
        s.height += 1.6 * smooth(-0.0015, 0.0015, s.z - flap)
        s.rgb *= (1 - 0.45 * np.exp(-((s.z - flap + 0.002) / 0.0028) ** 2))[..., None]
        for x in (-0.062, 0.062):
            s.shape(np.maximum(np.abs(s.x - x) - 0.009, np.abs(s.z + 0.075) - 0.062), 1.5, 0.0010, 0.4, canvas * 0.72, 0.9)
            s.shape(s.disc(x, -0.128, 0.0065), 1.6, 0.0009, 0.4, srgb('#5e5f57'), 1.0, PAINT)
        s.lay(smooth(-0.14, -0.24, s.z + 0.05 * s.noise(0.04, 8)) * 0.35, dust)
        s = P.sheet('felt', 0.36, 0.18, rgb=felt, rough=0.95, seed=464, z0=-0.18)
        s.wear(0.12), s.weave(0.07, False)
        for x in (-0.09, 0.09):
            s.seam(x, -0.18, x, 0, 0.9, 0.002)
        s.shape(np.abs(s.x) - 0.008, 1.8, 0.0009, 0.4, leather, 1.0, LEATHER)
        s.shape(s.box(0.0, -0.110, -0.095, 0.022, 0.002), 2.6, 0.0008, 0.4, V(0.24, 0.24, 0.23), 1.0, 0.42)
        s = P.sheet('cup', 0.34, 0.06, rgb=srgb('#2c2d2b'), rough=PAINT, seed=465)
        self.scratched(s, V(0.28, 0.28, 0.27))
        s = P.sheet('tin', 0.39, 0.275, rgb=tin, rough=PAINT, seed=466)         # the gas mask's tin: flutes, a lid with a catch
        f = np.cos((s.x / 0.39) * TAU * 24)
        on = smooth(0.012, 0.018, s.z) * smooth(0.206, 0.200, s.z)
        s.height += 1.5 * f * on
        s.rgb *= (1 + 0.10 * f * on)[..., None]
        for z in (0.010, 0.210, 0.268):
            s.height += 1.4 * np.exp(-((s.z - z) / 0.0022) ** 2)
        s.rgb *= (1 - 0.5 * np.exp(-((s.z - 0.2125) / 0.0018) ** 2))[..., None]
        self.scratched(s, V(0.17, 0.17, 0.16))
        s = P.sheet('messtin', 0.38, 0.155, rgb=tin, rough=PAINT, seed=467)
        s.rgb *= (1 - 0.5 * np.exp(-((s.z - 0.100) / 0.0016) ** 2))[..., None]
        s.height += 1.2 * smooth(0.099, 0.1015, s.z)
        s.shape(np.abs(np.abs(s.x) - 0.095) - 0.005, 1.2, 0.0009, 0.35)
        s.shape(np.abs(s.x) - 0.0075, 1.7, 0.0009, 0.4, leather, 1.0, LEATHER)
        self.scratched(s, V(0.17, 0.17, 0.16))
        s = P.sheet('roll', 0.36, 0.42, rgb=canvas, rough=CANVAS, seed=468)      # a coat, blanket or shelter cloth rolled up
        self.rolled(s)
        s.wear(0.08), s.weave(0.07, False)
        s.height += 3.2 * s.noise(0.05, 7, 3, (0.8, 0.35))
        s.rgb *= (1 - 0.45 * smooth(0.192, 0.206, np.abs(s.z - 0.21)))[..., None]
        for k in range(9):
            s.height -= 1.6 * np.exp(-((s.x + 0.17 - 0.042 * k - 0.010 * np.sin(s.z * 18 + k * 2)) / 0.0035) ** 2)
        s = P.sheet('spadecase', 0.22, 0.22, rgb=leather, rough=LEATHER, seed=469, z0=-0.22)
        self.hide(s, 1.3)
        s.shape(np.abs(np.maximum(np.abs(s.x) - 0.072, np.abs(s.z + 0.11) - 0.098)) - 0.0012, 1.0, 0.0008, 0.3)
        s.shape(np.maximum(np.abs(s.x) - 0.010, np.abs(s.z + 0.11) - 0.11), 1.8, 0.0009, 0.4)
        s = P.sheet('bayonet', 0.07, 0.40, rgb=srgb('#33353a'), rough=0.62, seed=470)
        s.lay(smooth(0.285, 0.292, s.z), srgb('#5b3b28'), 0.62)
        s.lay(np.exp(-((s.z - 0.288) / 0.006) ** 2), V(0.16, 0.16, 0.17), 0.45)
        s.lay(np.clip(s.noise(0.02, 3) - 0.35, 0, 0.5), V(0.16, 0.14, 0.12), 0.55)
        s = P.sheet('hide', 0.36, 0.34, rgb=V(0.115, 0.062, 0.035), rough=CANVAS, seed=471)
        h = s.noise(0.006, 3, 4, (2.5, 0.35))
        s.rgb *= (1 + 0.45 * h + 0.25 * s.noise(0.07, 4))[..., None]
        s.lay(smooth(0.12, 0.26, s.noise(0.13, 5, 3)) * 0.85, V(0.42, 0.36, 0.29))
        s.height += 0.9 * h
        self.steel_helmet(P.sheet('helmet', 0.86, 0.34, rgb=self.helmet_colour(), seed=472))
        self.neckwear()

    def helmet_colour(self):
        return old(self.main['hat'][1])

    def neckwear(self):
        """Collar and shoulder straps, plain."""
        for n, wide, high in (('collar', 0.44, 0.10), ('straps', 0.045, 0.125)):
            tint = self.main['collar'][0] if n == 'collar' else self.main['straps'][0] if self.main.get('straps') is not None else self.main['coat']
            s = self.page.sheet(n, wide, high, rgb=old(tint), rough=WOOL, seed=460)
            s.wear(0.07), s.weave(0.04)
            if n == 'collar':
                s.rgb[s.z < 0.020] *= 0.6
                s.stitch(-0.22, 0.0965, 0.22, 0.0965)
                self.tabs(s)
            else:
                d = s.box(0, 0.004, 0.121, 0.041, 0.016)
                s.height += 0.6 * np.exp(-(d / 0.0012) ** 2)
                self.strap(s, d)
                s.button(0, 0.108, 0.0075)

    def tabs(self, s):
        """Patches at the ends of the collar, without a badge."""

    def strap(self, s, d):
        s.stitch(-0.017, 0.01, -0.017, 0.11), s.stitch(0.017, 0.01, 0.017, 0.11)

    def rolled(self, s):
        """Colours of its own on the roll."""

    def hide(self, s, much=1.0):
        """Leather: pores, scuffs, and grease where it is handled."""
        s.rgb *= (1 + 0.18 * much * s.noise(0.05, 21) + 0.10 * s.noise(0.006, 22))[..., None]
        s.height += 0.16 * s.noise(0.0035, 23, 2) + 0.35 * much * s.noise(0.03, 24, 3)
        s.lay(np.clip(s.noise(0.02, 25) * 1.5 - 0.55, 0, 0.7) * much * 0.6, s.rgb.mean((0, 1)) * 1.6 + V(0.024, 0.016, 0.010), 0.74)

    def steel_helmet(self, s, chips=V(0.075, 0.060, 0.050), rim=0.13):
        """Paint gone dull, scratched along the rim (v up from the rim), dust."""
        paint_ = s.rgb[0, 0].copy()
        s.rough[:] = PAINT
        s.rgb *= (1 + 0.10 * s.noise(0.09, 3) + 0.05 * s.noise(0.006, 4))[..., None]
        s.height += 0.05 * s.noise(0.003, 5, 2) + 0.7 * s.noise(0.10, 6, 2)
        v = s.z / s.high
        s.lay(np.clip(s.noise(0.012, 7) * 2.2 - 0.9, 0, 1) * np.exp(-((v - rim) / 0.05) ** 2), chips, 0.62)
        r = np.random.default_rng(s.seed)
        for _ in range(40):
            x, z, l, a = r.uniform(-0.5, 0.5) * s.wide, r.uniform(0.15, 0.95) * s.high, r.uniform(0.003, 0.02), r.uniform(0, math.pi)
            s.shape(s.line(x, z, x + l * math.cos(a), z + l * math.sin(a))[0] - 0.0004, -0.15, 0.0006, 0.1, paint_ * r.uniform(1.25, 1.7))
        s.lay(np.clip(0.08 + 0.22 * s.noise(0.05, 8), 0, 0.25), V(0.160, 0.135, 0.100), 0.86)
        s.lay(0.25 * smooth(0.25, 0.10, v), V(0.10, 0.08, 0.055), 0.86)

    def scratched(self, s, metal):
        s.rgb *= (1 + 0.12 * s.noise(0.06, 13) + 0.05 * s.noise(0.008, 14))[..., None]
        s.lay(np.clip(s.noise(0.010, 15) * 2.4 - 1.15, 0, 0.8), metal, 0.60)
        s.lay(np.clip(0.12 + 0.35 * s.noise(0.05, 16), 0, 0.35), V(0.185, 0.150, 0.105), 0.86)

    # ---- dressing
    def surface(self):
        """On top of the shoulders, for straps."""
        a = self.garments[self.now.key]
        if not hasattr(a, 'roof'):
            arm = a.d['w'][:, [UPPER, FORE, HAND, UPPER + 4, FORE + 4, HAND + 4]].sum(1)
            a.roof = a.fine_p[(arm < 0.8) & (a.fine_p[:, 2] > 1.36)]
        return a.roof

    def over(self, y, t, off=0.008):
        """A place on top of the shoulder and which way it faces: t from 0 before to 1 behind."""
        R, x = self.surface(), 0.075 - 0.17 * t
        def z(px, py, wide):
            k = np.exp(-((R[:, 0] - px) ** 2 + (R[:, 1] - py) ** 2) / wide ** 2)
            return (R[:, 2] * k).sum() / k.sum()
        n = unit(V(-(z(x + 0.015, y, 0.015) - z(x - 0.015, y, 0.015)) / 0.03, -(z(x, y + 0.015, 0.015) - z(x, y - 0.015, 0.015)) / 0.03, 1))
        return V(x, y, z(x, y, 0.012)) + n * (off + 0.002), n

    def dress_(self, f, name, i, q):
        """The man f(q) of dress.py in what this wardrobe has."""
        h = zlib.crc32(name.encode()) % 12
        who = getattr(f, 'how', {})
        self.now = now = type('Now', (), {})()
        now.face, now.skin, now.parts, now.key, now.covered, now.stout = self.faces[(h + 5 * i) % len(self.faces)], None, [], None, 9.0, 0.0
        d = getattr(f, 'who', {})
        now.folk, now.free = bool(d), not who.get('weapon')
        now.she, now.child = 'skirt' in d, d.get('head_size', 1.0) > 1
        if now.child:
            now.face = faces.CHILDREN[1 if now.she else (h + i) % 2 * 2]
        elif 'OldWoman' in name:
            now.face = faces.GRANDMOTHERS[i % 2]
        elif now.she:
            now.face = faces.WOMEN[(h + 2 * i) % len(faces.WOMEN)]
        elif 'OldMan' in name:
            now.face, now.skin = (7, 3, 10, 1)[i % 4], self.skins.index('old')
        self.whose(now, who, i)
        now.stout = STOUT[(h + i) % len(STOUT)]
        with self.worn_by(q):
            m = f(q)
        self.fill(m, q)
        return self.reckon(m)

    def whose(self, now, who, i):
        """Men of North and of West Africa have skins 3 and 4 in dress.py."""
        s = who.get('skin', 0)
        if s == 3 and 'maghreb' in self.skins:
            now.face, now.skin = faces.MAGHREB[i % 2], self.skins.index('maghreb')
        if s == 4 and 'african' in self.skins:
            now.face, now.skin = faces.AFRICA[i % 2], self.skins.index('african')

    def fill(self, m, q):
        """Body and clothes last, with what is left of the triangles."""
        parts_, hat = self.now.parts, self.under(m)
        room = LIMIT[q] - m.triangles()
        whole = [(len(s.f), share) for s, share, _ in parts_]
        want = np.array([min(n, k * 9000) for n, k in whole])
        most = np.array([n for n, _ in whole], float)
        for _ in range(6):                      # each its share, none more than it has
            want = np.minimum(want * min(1.0, room / want.sum()) if want.sum() > room else want, most)
        for (s, _, key), n in zip(parts_, want):
            n = max(int(n // 250 * 250 if n > 1000 else n // 50 * 50 if n > 200 else n // 20 * 20), 16)       # in steps, so that many men share the very same shapes: the pack is smaller for it
            if key is None:
                t = s.thin(n)
            else:
                k = (key, q, n)
                if k not in self.thinned:
                    self.thinned[k] = s.thin(n)
                t = self.thinned[k]
                t = Skin(t.p, t.f, t.uv, (t.b0, t.b1, t.s), s.kind, s.tint)
                if key and key[0] == 'head' and hat:
                    t.p = hat(t.p)
            t.into(m, tint=self.coloured(t))
        if q < 2 and not getattr(self.now, 'blind', False):
            self.bodies.eyes(m, self.now.face)

    @staticmethod
    def under(m):
        """The room inside what he has on his head: a function that brings the places of a head, whosever it is, in under it."""
        if not m.f:
            return None
        p, f, kinds, held = np.concatenate(m.p), np.concatenate(m.f), np.array(m.kinds), np.array(m.b0)
        t = p[f[(kinds != 'skin') & (kinds != 'hair') & (held[f] == HEAD).all(1)]]
        t = t[t[:, :, 2].max(1) > 1.69]
        if not len(t):
            return None
        n, low, step = 48, 1.676, 0.004
        a = np.array([(i, j) for i in range(13) for j in range(13 - i)]) / 12
        s = (t[:, None, 0] + a[None, :, :1] * (t[:, None, 1] - t[:, None, 0]) + a[None, :, 1:] * (t[:, None, 2] - t[:, None, 0])).reshape(-1, 3)
        s = s[s[:, 2] > low]
        at = lambda q: (np.round(np.arctan2(q[:, 1], q[:, 0]) / TAU * n).astype(int) % n, np.clip(((q[:, 2] - low) / step).astype(int), 0, 59))
        R = np.full((n, 60), 9.0)
        np.minimum.at(R, at(s), np.hypot(s[:, 0], s[:, 1]))
        R = np.minimum.reduce([np.roll(R, k, 0) for k in (-1, 0, 1)])
        R = np.minimum(R, np.pad(R, ((0, 0), (1, 0)), constant_values=9)[:, :-1])          # not below its edge

        def f_(q):
            q, r = q.copy(), np.hypot(q[:, 0], q[:, 1])
            k = np.where(q[:, 2] > low, np.minimum(1, np.maximum(R[at(q)] - 0.007, 0.02) / np.maximum(r, 1e-6)), 1)
            q[:, :2] *= k[:, None]
            return q
        return f_

    def coloured(self, t):
        """A garment whose sleeves are not of the cloth of its front."""
        if not isinstance(t.tint, dict):
            return t.tint
        c, out = t.uv.mean(1), np.zeros((len(t.f), 3))
        for n, tint in t.tint.items():
            k = self.C[n]
            at = (c[:, 0] * kit.ATLAS > k.x - 3) & (c[:, 0] * kit.ATLAS < k.x + k.w + 3) & ((1 - c[:, 1]) * kit.ATLAS > k.y - 3) & ((1 - c[:, 1]) * kit.ATLAS < k.y + k.h + 3)
            out[at] = tint
        return out

    def reckon(self, m):
        """Tints against the page; 1 / BRIGHT leaves a chart as it is painted."""
        u = np.concatenate(m.uv) * kit.ATLAS
        x, y = u[:, 0], kit.ATLAS - u[:, 1]
        T, out = np.concatenate([np.asarray(t, float) for t in m.tint]), None
        out = np.full_like(T, 0.8 / 0.3)
        for n, c in self.C.items():
            at = (x >= c.x - 1) & (x <= c.x + c.w + 1) & (y >= c.y - 1) & (y <= c.y + c.h + 1)
            out[at] = 0.8 / np.maximum(self.page.nominal.get(n, V(0.8, 0.8, 0.8)), 0.004)
        m.tint = [np.clip(T * out / BRIGHT, 0, 1)]
        return m

    @contextlib.contextmanager
    def worn_by(self, q):
        """While this lasts, body.py and gear.py draw with what is here."""
        swap = [(b, k, getattr(self, 'b_' + k)) for k in ('head', 'hands', 'trousers', 'boots', 'jacket', 'sleeves', 'collar', 'shoulder_straps', 'belt', 'legs_bare', 'pelvis')]
        swap += [(g, k, getattr(self, 'g_' + k)) for k in ('three_pouches', 'pouch', 'two_pouches', 'bread_bag', 'canteen', 'gas_tin', 'spade', 'mess_tin', 'roll', 'y_straps', 'side_bag', 'back_pack', 'holster', 'lying_collar', 'stripes', 'armband', 'shell', 'dome', 'chin_strap', 'comb')]
        swap += [(civil, k, getattr(self, 'c_' + k)) for k in ('skirt', 'apron')]
        swap += [(dress, 'settle', lambda m, deep=0.024, f=dress.settle: f(m, deep)), (arms, 'NEAR', q == 0)]
        kept = [(o, k, getattr(o, k)) for o, k, _ in swap]
        charts, hats = dict(paint.C), dict(g.HATS)
        paint.C.update(self.C)

        def higher(put, much):                  # these heads carry them a finger higher, caps two
            def f(m, q, *tints):
                since = len(m.p)
                put(m, q, *tints)
                m.p[since:] = [p + V(0, 0, much) for p in m.p[since:]]
            return f
        g.HATS.update({k: (higher(self.g_stahlhelm if k == 'stahlhelm' else f, 0.019 if k == 'adrian' else 0.010 if c < 1.735 or k == 'mk1' else 0.028), c) for k, (f, c) in hats.items() if c < 2})
        for o, k, f in swap:
            setattr(o, k, f)
        try:
            yield
        finally:
            for o, k, f in kept:
                setattr(o, k, f)
            paint.C.clear(), paint.C.update(charts)
            g.HATS.update(hats)
            b.WORN = None

    # ---- body.py, finer
    def b_head(self, m, q, skin, covered=1.0, hair=None):
        now, up = self.now, covered if covered < 1.735 else 1.722 if covered < 2 else 9.0        # under a cap it ends with the cap's edge
        key = 'head', now.face, now.skin, up
        now.parts.append((self.once(key, lambda: self.bodies.skin_of(now.face, 10 ** 6, up, now.skin), WHITE), 0.15, key))
        self.now.covered = covered

    def b_hands(self, m, q, tint, kind='skin'):
        skin = self.skins[self.now.skin if self.now.skin is not None else faces.FACES[self.now.face]['skin'] % len(self.skins)]
        tone = faces.SKINS[skin]['tone'] * V(0.97, 0.90, 0.88) / 0.8 if kind == 'skin' else tint
        face, free = self.now.face, self.now.free
        for i in (0, 1):
            key = 'hand', i, face, free
            self.now.parts.append((self.once(key, lambda: self.bodies.hands(face, 10 ** 6, free)[i], tone), 0.038, key))

    def b_pelvis(self, m, q, cloth, full=False):
        pass                                    # the trousers have a seat

    def b_trousers(self, m, q, cloth, low=0.388, grow=1.0, chart='trouser', shins=None, flare=0.0):
        a = self.garments[('trousers' if low > 0.3 else 'long', '')]
        self.now.legs = cloth, a, flare * 0.45

    def b_legs_bare(self, m, q, tint, grow=0.66):
        """Stockinged legs from the shoe to under the skirt."""
        m.kind = 'cloth'
        T = np.array([(0.085, 0.034, 0.031), (0.13, 0.036, 0.033), (0.20, 0.046, 0.043), (0.29, 0.057, 0.053), (0.36, 0.056, 0.053), (0.43, 0.050, 0.049), (0.50, 0.056, 0.053), (0.58, 0.061, 0.060), (0.66, 0.070, 0.069)])
        for s in (0, 1):
            zs = T[:, 0] if q == 0 else T[::3, 0]
            r = [ring(V(-0.020 * smooth(0.10, 0.30, z) * smooth(0.55, 0.36, z), HIP[1] * (1 - 2 * s), z), -X, Y, *(np.interp(z, T[:, 0], T[:, k]) for k in (1, 2)), 12 if q == 0 else 7 if q == 1 else 5) for z in zs]
            loft(m, r, self.C['cloth'], tint, [b.leg_w(z, s) for z in zs])

    def b_boots(self, m, q, leather, shaft=0.405, chart='boot', shin=None, shin_kind='leather'):
        boots(m, q, self.C, leather, max(shaft, 0.14), shin)

    def b_jacket(self, m, q, coat, upper, skirt, hem=0.735, z0=None, flare=0.0, thick=0.0, turned=False):
        now = self.now
        shape, cut = self.garment(upper, skirt, hem)
        now.key = key = self.civil(shape, skirt, now.she) if now.folk else shape, cut
        a = self.garments[key]
        b.WORN, b.THICK = self.worn[key[0]], 0.0
        stout = now.stout
        n, one = f'{key[0]}.{key[1]}.', ('coat', key, stout, hem, turned)
        s = self.once(one, lambda: a.skin(stout, pieces=None if skirt else range(6), hem=hem if skirt else None, turned=turned), {f'{n}{k}': coat for k in range(8 if skirt else 6)})
        now.coat = s, n
        now.parts.append((s, 0.31 if shape == 'coat' else 0.255, one))
        if hasattr(now, 'legs'):                # what the coat hides of the trousers is left out
            cloth, t, fl = now.legs
            if not skirt:
                keep = lambda c: c[:, 2] < 1.045
            elif shape == 'coat':
                keep = lambda c: c[:, 2] < (1.03 if turned else hem + 0.43)
            else:
                keep = lambda c: (c[:, 2] < (0.90 if q == 0 else 0.86)) | (c[:, 0] > 0) & (np.abs(c[:, 1]) < 0.13) & (c[:, 2] < 0.99)
            one = 'legs', t.name, bool(skirt), shape, q == 0, fl, stout, hem if shape == 'coat' else 0, turned
            now.parts.append((self.once(one, lambda: t.skin(stout * 0.6, keep, flare=fl), cloth), 0.09 if skirt else 0.13, one))

    def b_sleeves(self, m, q, coat, chart='sleeve', grow=1.0, end=None):
        s, n = self.now.coat
        s.tint = {**s.tint, **{f'{n}{k}': coat for k in range(2, 6)}}

    def b_collar(self, m, q, tint, chart='collar', high=0.052, wide=1.0):
        if self.now.key[1].startswith('sailor'):
            return
        open_ = any(self.now.key[1].startswith(k) for k in ('italian', 'blackshirt', 'officer', 'suit', 'vest'))
        turnover(m, min(q, 2), self.C, self.neck[self.now.key[0]], 0.16 if open_ else 0.05, 'collar' if chart in ('collar', 'patches') else 'cloth', self.shirt(tint) if open_ else tint, 0.8 if open_ else 1.0)

    def shirt(self, tint):
        k = self.now.key[1]
        return srgb('#747a69') / 0.8 if k.startswith('italian') else srgb('#292828') / 0.8 if k.startswith('black') else srgb('#998d6b') / 0.8 if k.startswith('officer') else srgb('#c4bdab') / 0.8

    def g_lying_collar(self, m, q, tint):
        """The collar of a tunic worn open, round the neck and down to the lapels."""
        if q > 1:
            return
        rim = self.neck[self.now.key[0]]
        wide = lambda t: (rim(t)[0] + 0.006, rim(t)[1] - 0.004)
        turnover(m, q, self.C, wide, 0.50, 'cloth', tint, 0.55)

    def b_shoulder_straps(self, m, q, tint, chart='straps'):
        if q:
            return
        m.kind = 'cloth'
        for s in (1, -1):
            pts = [self.over(s * y, 0.52 + 0.02 * i, 0.004) for i, y in enumerate((0.086, 0.108, 0.131, 0.154, 0.176))]
            ribbon(m, [p for p, _ in pts][::-1], [n for _, n in pts][::-1], 0.044, self.C['straps'], tint, (CLAV + ARM[s < 0], CHEST, 0.7), 0.003, sides=False)

    def b_belt(self, m, q, leather, z=1.045, high=0.046, buckle='#8e8f88'):
        if q == 2:
            return
        n = 36 if q == 0 else 16
        ph = math.pi + np.arange(n) * TAU / n
        r = np.max([np.hypot(*b.torso_ring(z + k * high / 2, ph, 0.004)[:, :2].T) for k in (-1, 0, 1)], 0)
        r = np.maximum(r, 0.5 * (np.roll(r, 1) + np.roll(r, -1)))           # leather does not follow every fold
        ring_ = lambda zz, grow, more=0.001 if q == 0 else 0.006: np.stack([np.cos(ph) * (r + grow + more), np.sin(ph) * (r + grow + more), np.full(n, zz)], 1)
        m.kind = 'leather'
        R = [ring_(z - high / 2, -0.004), ring_(z - high / 2, 0.002), ring_(z + high / 2, 0.002), ring_(z + high / 2, -0.004)]
        loft(m, R if q == 0 else R[1:3], self.C['belt' if buckle else 'cloth'], leather, b.torso_w, vs=[0, 0.02, 0.98, 1] if q == 0 else [0, 1], crease=30)
        if q == 0 and buckle:
            m.kind = 'steel'
            p, _ = b.surf(0, z, 0.010)
            pillow(m, self.C, 'steel', (0.006, 0.060, 0.045), 0.4, 10, 3, 7, srgb(buckle) / 0.8, b.torso_w(p), at=p + V(-0.002, 0, 0.0225))

    # ---- civil.py, finer
    def c_skirt(self, m, q, tint, hem=0.36, flare=0.055, chart='long_skirt'):
        a = self.garments[('skirt_w', chart)]
        s = a.skin(self.now.stout, hem=hem)
        s.tint, self.now.hem = tint, hem
        self.now.parts.append((s, 0.20, ('skirt', chart, hem, self.now.stout)))

    def c_apron(self, m, q, tint, low=0.50):
        """Laid over the skirt, so that it folds with it."""
        if q > 1:
            return
        m.kind = 'cloth'
        n, k = (9, 9) if q == 0 else (5, 5)
        hem, P, U, W = getattr(self.now, 'hem', 0.36), [], [], []
        up = lambda z: 1.0 - (1.0 - z) * (1.0 - 0.36) / (1.0 - hem) if z < 1.0 else z           # where that height is on the skirt as it was cut
        for z in np.linspace(max(0.46, hem + 0.06), 1.05, k):
            ph = np.linspace(-0.72, 0.72, n)
            r = self.worn['skirt_w'](ph, up(z)) + 0.010 + self.now.stout
            P += list(np.stack([np.cos(ph) * r, np.sin(ph) * r, np.full(n, z)], 1))
            U += list(self.C['canvas'].at(np.linspace(0, 1, n), (z - 0.4) / 0.66))
            for y in np.sin(ph) * r:
                s, out = int(y < 0), float(smooth(0.0, 0.12, abs(y)))
                W.append((THIGH + LEG[s], HIPS, 0.72 * out * float(smooth(1.0, 0.72, z))))
        F = [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(k - 1) for j in range(n - 1)]
        m.add(P, U, F, tint, W, 180, close=False)

    # ---- gear.py, finer
    B = (HIPS, HIPS, 1)

    def g_pouch(self, q, tint, wide=0.10, high=0.11, deep=0.045, taper=(0.85, 1)):
        m = Mesh()
        m.kind = 'leather'
        pillow(m, self.C, 'pouch', (deep, wide, high), 0.55, 8 if q == 0 else 6, 3 if q == 0 else 2, 5, tint, self.B, at=V(0, 0, high * 0.4))
        return m

    def g_holster(self, q, tint, long=0.20):
        m = Mesh()
        m.kind = 'leather'
        pillow(m, self.C, 'pouch', (0.042, 0.110, long + 0.03), 0.9, 10 if q == 0 else 6, 4 if q == 0 else 2, 3.4, tint, self.B, taper=1.12, at=V(0, 0, 0.03))
        return m

    def g_three_pouches(self, q, leather):
        m = Mesh()
        for k in (-1, 0, 1) if q == 0 else (0,):
            if q == 0:                          # each lies on the belt's round for itself
                a = k * 0.055 / 0.150
                m.join(self.g_pouch(q, leather, 0.052, 0.090, 0.036), rot(math.degrees(a)), V(-0.150 * (1 - math.cos(a)), 0.150 * math.sin(a), 0))
            else:
                m.join(self.g_pouch(q, leather, 0.160, 0.090, 0.036))
        return m

    def g_two_pouches(self, q, tint):
        if q:
            return self.g_pouch(q, tint, 0.110, 0.085, 0.040)
        m = Mesh()
        for s in (-1, 1):
            m.join(self.g_pouch(q, tint, 0.054, 0.085, 0.040), t=(0, s * 0.029, 0))
        return m

    def bag(self, q, tint, wide, high, deep, w, chart='bag'):
        p = Mesh()
        p.kind = 'gear'
        n = 14 if q == 0 else 6
        rows_ = [(0.0, 0.12, 0.86), (-0.125, 0.50, 0.93), (-0.42, 0.88, 1.0), (-0.75, 1.0, 1.0), (-0.94, 0.72, 0.91), (-1.0, 0.24, 0.78)]
        rows_ = rows_ if q == 0 else [rows_[k] for k in (0, 2, 4)]
        loft(p, [ring(V(deep / 2 * x, 0, high * z), -X, -Y, deep / 2 * x + 0.002, wide / 2 * k, n, power=3.6, start=0) for z, x, k in rows_[::-1]], self.C[chart], tint, w, (True, True), vs=[1 + z for z, _, _ in rows_[::-1]], crease=70)
        return p

    def g_bread_bag(self, q, tint):
        return self.bag(q, tint, 0.232, 0.24, 0.066, (HIPS, THIGH + 3, 0.62))

    def g_side_bag(self, q, tint, wide=0.27, high=0.25, deep=0.075):
        return self.bag(q, tint, wide, high, deep, self.B)

    def g_canteen(self, q, felt, cup=None):
        p = Mesh()
        w = (HIPS, THIGH + 3, 0.62)
        n = 14 if q == 0 else 6
        p.kind = 'gear'
        rows_ = [(-0.182, 0.014, 0.034), (-0.175, 0.026, 0.056), (-0.150, 0.035, 0.068), (-0.10, 0.037, 0.070), (-0.055, 0.034, 0.063), (-0.030, 0.022, 0.040), (-0.018, 0.013, 0.018)]
        rows_ = rows_ if q == 0 else rows_[1::2]
        loft(p, [ring(V(0.040, 0, z), -X, -Y, a, r, n, start=0) for z, a, r in rows_], self.C['felt'], felt, w, (True, True), vs=[(z + 0.182) / 0.165 for z, _, _ in rows_], crease=80)
        if q == 0:
            p.kind = 'steel'
            loft(p, [ring(V(0.040, 0, z), -X, -Y, a, r, n, start=0) for z, a, r in ((-0.052, 0.036, 0.062), (-0.050, 0.038, 0.065), (-0.004, 0.034, 0.055), (0.004, 0.028, 0.046))], self.C['cup'], srgb('#2c2d2b') / 0.8, w, (False, True), crease=45)
        return p

    def g_gas_tin(self, q, tint):
        p = Mesh()
        p.kind = 'helmet'
        n = 16 if q == 0 else 7
        rows_ = [(-0.1375, 0.054), (-0.1355, 0.0595), (0.072, 0.0600), (0.073, 0.0630), (0.131, 0.0630), (0.1375, 0.058)] if q == 0 else [(-0.1375, 0.060), (0.1375, 0.062)]
        loft(p, [ring(V(0, y, 0), Z, X, r, r, n) for y, r in rows_], self.C['tin'], tint, (HIPS, SPINE, 0.6), (True, True), vs=[(y + 0.1375) / 0.275 for y, _ in rows_], crease=48)
        return p

    def g_mess_tin(self, q, tint):
        p = Mesh()
        p.kind = 'helmet'
        n = 16 if q == 0 else 7
        rows_ = [(-0.085, 0.030, 0.062), (-0.080, 0.0365, 0.069), (0.012, 0.0395, 0.0735), (0.013, 0.0425, 0.077), (0.060, 0.0405, 0.073), (0.068, 0.034, 0.066)] if q == 0 else [(-0.085, 0.038, 0.071), (0.068, 0.041, 0.075)]
        def bean(r):                            # hollow on the side of the back
            r = r.copy()
            k = r[:, 0] < 0.040
            r[k, 0] += 0.016 * np.exp(-(r[k, 1] / 0.040) ** 2)
            return r
        loft(p, [bean(ring(V(0.040, 0, z), -X, -Y, a, w, n, power=2.4, start=0)) for z, a, w in rows_], self.C['messtin'], tint, (CHEST, SPINE, 0.5), (True, True), vs=[(z + 0.085) / 0.153 for z, _, _ in rows_], crease=48)
        return p

    def g_roll(self, q, length, r, tint, straps=None, chart='canvas'):
        p = Mesh()
        p.kind = 'gear'
        n, k = (14, 11) if q == 0 else (6, 3)
        ys, rnd, R = np.linspace(-1, 1, k), np.random.default_rng(5), []
        for y in ys:
            a = r * (1 - 0.10 * math.exp(-((abs(y) - 0.55) / 0.09) ** 2)) * (0.86 if abs(y) == 1 else 1)
            c = ring(V(r * 0.95 - 0.012 * y * y, y * length / 2, -0.016 * y * y), Z, X, a * 0.94, a, n)
            R.append(c + (c - c.mean(0)) * rnd.uniform(-0.05, 0.05, (n, 1)) * (q == 0))
        loft(p, R, self.C['roll'], tint, (CHEST, CHEST, 1), (True, True), crease=80)
        if q == 0 and straps is not None:
            p.kind = 'leather'
            for y in (-0.55, 0.55):
                loft(p, [ring(V(r * 0.95 - 0.004, y * length / 2 + d, -0.005), Z, X, r * 0.90 + t, r * 0.95 + t, 12) for d, t in ((-0.009, 0.0), (-0.0085, 0.003), (0.0085, 0.003), (0.009, 0.0))], self.C['strap'].part(0, 1, 0, 0.6), straps, (CHEST, CHEST, 1), crease=40)
        return p

    def g_spade(self, q, leather, wood):
        """The short spade in its case on the left hip, the bayonet strapped to it."""
        p = Mesh()
        w = (HIPS, THIGH, 0.60)
        p.kind = 'leather'
        pillow(p, self.C, 'spadecase', (0.018, 0.150, 0.200), 0.8, 12 if q == 0 else 6, 4 if q == 0 else 2, 5, leather, w)
        if q == 0:
            p.kind = 'wood'
            path(p, [V(0.010, 0, -0.195), V(0.012, 0, -0.33), V(0.012, 0, -0.445), V(0.012, 0, -0.462)], [0.0145, 0.0150, 0.0185, 0.013], 8, self.C['wood'].part(0, 0.7, 0.1, 0.9), srgb('#5c4433') / 0.8, w)
            own = srgb('#33353a') / 0.8
            p.kind = 'steel'
            path(p, [V(0.026, -0.030, -0.245), V(0.027, -0.030, -0.230), V(0.029, -0.030, 0.035)], [(0.004, 0.003), (0.0095, 0.0065), (0.0125, 0.0085)], 8, self.C['bayonet'].part(0, 1, 0, 0.70), own, w, up=Y)
            p.kind = 'wood'
            path(p, [V(0.029, -0.030, 0.036), V(0.029, -0.030, 0.085), V(0.030, -0.030, 0.140), V(0.030, -0.030, 0.150)], [(0.0125, 0.0085), (0.0105, 0.0080), (0.0135, 0.0085), (0.010, 0.006)], 8, self.C['bayonet'].part(0, 1, 0.73, 1), own, w, up=Y)
        return p

    def g_back_pack(self, q, tint, wide=0.30, high=0.33, deep=0.12, leather=None, blanket=None, hide=None):
        p = Mesh()
        w = (CHEST, SPINE, 0.75)
        if q >= 2:
            p.kind = 'gear'
            box(p, V(0, -wide / 2 - 0.03, -high * 0.95), V(deep * 0.9, wide / 2 + 0.03, 0.04), self.C['canvas'], (tint if blanket is None else blanket) * 0.85, w, skip='bd')
            return p
        p.kind = 'gear'
        pillow(p, self.C, 'canvas' if hide is None else 'hide', (deep, wide, high), 0.55, 14 if q == 0 else 6, 5 if q == 0 else 2, 6, tint if hide is None else V(1, 1, 1) * 0.115 / 0.8 * V(1, 0.54, 0.30), w, taper=0.98)
        if leather is not None and q == 0:
            p.kind = 'leather'
            for y in (-0.3, 0.3):
                ribbon(p, [V(deep + 0.004, y * wide, -high * 0.93), V(deep + 0.005, y * wide, -high * 0.5), V(deep + 0.004, y * wide, -high * 0.08), V(deep * 0.6, y * wide, 0.010)], [X, X, X, Z], 0.018, self.C['strap'], leather, w, 0.003, sides=False)
        if blanket is not None:                 # the horseshoe
            p.kind = 'gear'
            r, x, k = 0.046, deep * 0.5, (9, 4)[min(q, 1)]
            pts = []
            for t in np.linspace(-1, 1, 11 if q == 0 else 6):       # down one side, over the top and down the other
                a = np.clip((abs(t) - 0.28) / 0.22, 0, 1) * math.pi / 2
                pts.append(V(x, np.sign(t) * (min(abs(t), 0.28) / 0.28 * wide * 0.36 + math.sin(a) * (wide * 0.14 + r * 0.8)), r * 0.9 - (1 - math.cos(a)) * 0.07 - max(0.0, abs(t) - 0.5) / 0.5 * (high * 0.85 - 0.03)))
            path(p, pts, [r * 0.9] + [r] * (len(pts) - 2) + [r * 0.9], k, self.C['roll'], blanket, w, up=X)
        return p

    def lay(self, m, pts, wide, tint):
        k = len(pts) * 2
        ribbon(m, [p for p, _ in pts], [n for _, n in pts], wide, self.C['strap'], tint, (0, 0, 1), 0.0035, sides=False)
        for i in range(k):
            m.b0[-k + i], m.b1[-k + i], m.w[-k + i] = b.torso_w(m.p[-1][i])

    def g_y_straps(self, m, q, leather, wide=0.026):
        """Over the shoulders to a ring between the shoulder blades and down to the belt."""
        if q:
            return
        m.kind = 'leather'
        on = lambda a, z: b.surf(a, z, 0.013 + 0.6 * max(self.now.stout, 0))
        for s in (1, -1):
            pts = [on(s * a, z) for a, z in ((33, 1.075), (34, 1.13), (35, 1.19), (36, 1.25), (37, 1.31), (39, 1.36), (43, 1.41), (50, 1.445))]
            pts += [self.over(s * y, t, 0.012) for y, t in ((0.098, 0.35), (0.100, 0.5), (0.098, 0.65), (0.092, 0.8))]
            pts += [on(s * a, z) for a, z in ((150, 1.43), (156, 1.39), (163, 1.345), (171, 1.30), (177, 1.27))]
            self.lay(m, pts, wide, leather)
        self.lay(m, [on(180, z) for z in (1.275, 1.23, 1.18, 1.13, 1.08)], wide, leather)

    def g_chin_strap(self, m, q, tint):
        if q:
            return
        m.kind = 'leather'
        pts = [V(0.014, 0.094, 1.690), V(0.026, 0.0795, 1.630), V(0.044, 0.066, 1.585), V(0.066, 0.040, 1.548), V(0.078, 0.0, 1.538)]
        nrm = [V(0.1, 1, 0), V(0.2, 1, -0.1), V(0.4, 0.8, -0.5), V(0.4, 0.4, -0.8), V(0.5, 0, -0.85)]
        ribbon(m, pts + [p * V(1, -1, 1) for p in pts[-2::-1]], nrm + [n * V(1, -1, 1) for n in nrm[-2::-1]], 0.014, self.C['strap'], tint, (HEAD, HEAD, 1), 0.002, sides=False)

    def g_stripes(self, m, q, tint, flare=0.0, grow=1.0, wide=0.030):
        """Down the outer seams of breeches."""
        if q > 1:
            return
        cloth, a, fl = self.now.legs
        s = a.skin(0.004, flare=fl)
        m.kind = 'cloth'
        for e in (1, -1):
            pts = []
            for z in np.linspace(0.93, 0.45, 8 if q == 0 else 4):
                k = s.p[(np.abs(s.p[:, 2] - z) < 0.025) & (s.p[:, 1] * e > 0)]
                j = np.argmax(k[:, 1] * e)
                pts.append((V(float(k[j, 0]), float(k[j, 1]), z) + V(0, e * 0.002, 0), V(0, e, 0)))
            ribbon(m, [p for p, _ in pts], [n for _, n in pts], wide, self.C['cloth'], tint, (0, 0, 1), 0.002, sides=False)
            for i in range(len(pts) * 2):
                m.b0[-len(pts) * 2 + i], m.b1[-len(pts) * 2 + i], m.w[-len(pts) * 2 + i] = b.leg_w(m.p[-1][i][2], int(e < 0))

    def g_armband(self, m, q, tint, side=0):
        if q > 1:
            return
        m.kind = 'cloth'
        mir = V(1, 1 - 2 * side, 1)
        d, o = ARM_DIR * mir, SHOULDER * mir
        a = self.garments[self.now.key]
        q_ = a.p - o
        t = q_ @ d
        on = (t > 0.09) & (t < 0.21) & (a.w[:, UPPER + ARM[side]] > 0.7)
        c = (q_[on] - np.outer(t[on], d)).mean(0)
        r = np.quantile(np.linalg.norm(q_[on] - np.outer(t[on], d) - c, axis=1), 0.9) + 0.004
        out = np.cross(d, X)
        loft(m, [ring(o + c + d * z, -X, out, r, r, 14 if q == 0 else 6) for z in (0.10, 0.20)], self.C['cloth'], tint, (UPPER + ARM[side], UPPER + ARM[side], 1))

    def g_shell(self, m, q, tint, top, rim, step=None, crown=0.62, n=None, inside=True, centre=0.012, chart='helmet', kind='helmet', brow=0.0):
        """Helmets as gear.py gives their rims, rounder and with an edge that has a thickness."""
        chart = 'helmet' if chart == 'rough' else chart if chart in self.C and self.C[chart].w > 20 else 'cloth'
        n = (24, 12, 7)[q]
        ph = np.arange(n) * TAU / n + math.pi
        R = np.array([rim(a) for a in ph])
        S = np.array([step(a) for a in ph]) if step else R
        at = lambda f, grow=0.0, lift=0.0: np.stack([centre + (f[:, 0] + grow) * np.cos(ph), (f[:, 1] + grow) * np.sin(ph), f[:, 2] + lift], 1)
        rows_, vs = [], []
        if inside and q == 0:
            rows_ += [at(R, -0.045, 0.050), at(R, -0.024, 0.026), at(R, -0.0015, 0.0035)]
            vs += [0.0, 0.05, 0.10]
        rows_.append(at(R)), vs.append(0.13)
        if step and q < 2:
            if q == 0:
                rows_.append(at(R * 0.45 + S * 0.55 + V(0, 0, -0.004))), vs.append(0.22)
            rows_.append(at(S)), vs.append(0.33)
        base = at(S) if step and q < 2 else at(R)
        tip = V(centre - 0.004, 0, top)
        for t in ((0.22, 0.44, 0.64, 0.80, 0.92, 0.98) if q == 0 else (0.40, 0.75, 0.94) if q == 1 else (0.6,)):
            k = math.cos(math.asin(t)) ** (0.86 if crown > 0.6 else 0.80)
            r = V(centre - 0.004 * t, 0, 0) + (base - V(centre, 0, 0)) * V(k, k, 0)
            r[:, 2] = base[:, 2] + (top - base[:, 2]) * t
            rows_.append(r), vs.append(0.33 + 0.65 * t)
        m.kind = kind
        loft(m, rows_, self.C[chart], tint, (HEAD, HEAD, 1), (False, True), vs=vs, crease=62, close=False, tips=(None, tip))
        g.upward(m)

    def g_comb(self, m, q, tint, x0, x1, z0, zt, high, wide=0.010):
        """The crest along the top, laid on the bowl."""
        if q > 1:
            return
        pts = [V(x, 0, 1.700 + 0.107 * max(0.0, 1 - (abs(x - 0.006) / 0.126) ** 2.2) ** 0.5 + high * 0.30) for x in np.linspace(x0, x1, 11 if q == 0 else 5)]
        n = len(pts)
        m.kind = 'helmet'
        path(m, pts, [(wide * 0.6, high * 0.35)] + [(wide, high)] * (n - 2) + [(wide * 0.6, high * 0.35)], 6 if q == 0 else 4, self.C['helmet'].part(0, 1, 0.4, 0.9), tint * 0.95, (HEAD, HEAD, 1))

    def g_stahlhelm(self, m, q, tint):
        """M35: 285 by 235 by 155 mm. The rim turned under, a skirt over ears and neck, two rivets with air holes."""
        front = lambda a: max(0.0, math.cos(a))
        rim = lambda a: (0.148 if math.cos(a) > 0 else 0.146, 0.1185, 1.650 + 0.050 * front(a) ** 1.5 - 0.005 * abs(math.sin(a)) + 0.003 * max(0.0, -math.cos(a)))
        step = lambda a: (0.1235 if math.cos(a) > 0 else 0.1250, 0.1025, 1.697 + 0.020 * front(a) ** 1.5)
        self.g_shell(m, q, tint, 1.8095, rim, step, 0.70)
        if q == 0:
            m.kind = 'steel'
            for s in (1, -1):
                tube(m, V(0.040, s * 0.1000, 1.722), V(0.041, s * 0.1055, 1.723), 0.0062, 0.0050, 7, self.C['helmet'].part(0.4, 0.5, 0.5, 0.6), tint * 0.8, (HEAD, HEAD, 1), (False, True))

    def g_dome(self, m, q, tint, rows, tip, chart='cloth', kind='cloth', centre=0.008):
        """Caps: rounder, between the rings a curve."""
        if q >= 2:
            rows, tint = [rows[0], rows[-1]], tint * 0.9
        elif q == 0 and len(rows) > 2:
            t = np.array(rows, float)
            k = np.linspace(0, len(t) - 1, 2 * len(t) - 1)
            r = np.stack([np.interp(k, np.arange(len(t)), t[:, j]) for j in range(4)], 1)
            r[1:-1:2] += (r[1:-1:2] - r[1:-1:2]) * 0
            bow = np.zeros_like(r)
            bow[1:-1:2, 1:] = 0.0022
            rows = list(r + bow)
        m.kind = kind
        n = (20, 10, 6)[q]
        chart = chart if chart in self.C and self.C[chart].w > 20 else 'cloth'
        r = [ring(V(centre, 0, z), X, Y, f, w, n, back=bk, start=math.pi) for z, f, bk, w in rows]
        loft(m, r, self.C[chart], tint, (HEAD, HEAD, 1), (False, True), tips=(None, V(centre, 0, tip)), crease=50, close=False)
        g.upward(m)

    # ---- for men.py
    def looks(self, far):
        out = {}
        for n in self.looks_:
            out[n] = [self.five(f, n, i) for i, f in enumerate(far[n])]
        return out

    SELDOM = ('Wounded', 'Wireless', 'Signaller', 'Driver', 'Airman', 'Groundman', 'Sailor', 'Railwayman', 'Fireman', 'Policeman', 'StaffOfficer', 'Landing', 'Police', 'Marine', 'Colonial', 'Alpine', 'Fortress', 'BorderGuard', 'Guard', 'Moroccan', 'Requete', 'Blackshirt', 'Bersagliere',
              'AtRifle', 'Recruit', 'Frontier', 'Motor', 'Nurse', 'Winter', 'EngineerBare', 'African', 'Austrian', 'Hungarian', 'Romanian', 'Early')

    def often(self, name):
        """Whether one meets him so often that he gets the finest level; the others begin with the second."""
        return not any(k in name for k in self.SELDOM)

    def five(self, f, name, i):
        """All five levels of a man: three from here, two of dress.py, with this page's plain corner."""
        def build(q):
            if q < 3:
                return self.dress_(f, name, i, max(q, 0 if self.often(name) else 1))
            kept = paint.C['plain']
            paint.C['plain'] = self.C['plain']
            try:
                m = f(q - 1)
            finally:
                paint.C['plain'] = kept
            m.tint = [np.clip(np.asarray(t, float) / BRIGHT, 0, 1) for t in m.tint]
            return m
        return build
