# The surfaces of great cities: one page of 2048 x 2048 texels, `stone`, painted here by numbers like tex.py's, nothing from outside. Limestone, slate, zinc and lead, iron and glass, the windows,
# doors, carvings and railings of palaces, churches, stations and town houses; what has holes (railings, lattices, dormers) is cut out by its opacity.
# Strips repeat sideways every 51.2 m; cells stand above them. A painted thing has a height for every texel, and light from the upper left, shadow and soot come out of that. sRGB, row 0 at the bottom.
import numpy as np, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tex import noise, lerp, step, grid, shade, rnd, full, scatter, png

W = H = 2048; PPM, PAD, DPM = 40, 4, 64
LIME, SOOT, PALE = (.655, .615, .535), (.30, .285, .26), (.755, .715, .625)
GLASS, WHITE, IRON = (.075, .085, .095), (.70, .69, .64), (.055, .055, .058)
def blur(a, r, wrap=True):                                              # three boxes one after the other are nearly a bell
    r = max(1, int(round(r)))
    for ax in (0, 1):
        for _ in range(3): b = np.pad(a, [(r + 1, r) if i == ax else (0, 0) for i in (0, 1)], 'wrap' if wrap and ax else 'edge'); c = np.cumsum(b, ax); a = (np.take(c, range(2 * r + 1, b.shape[ax]), ax) - np.take(c, range(0, b.shape[ax] - 2 * r - 1), ax)) / (2 * r + 1)
    return a
def relief(z, c, ppm, wrap=True, seed=1, dirt=1.0, deep=22):
    """Colour c under heights z (metres): light from the upper left, the shadow things throw, dark corners, and soot that rain washes down from every ledge."""
    h, w = z.shape; m = deep + 2; q = np.pad(z, ((m, m), (0, 0)), 'edge'); q = np.pad(q, ((0, 0), (m, m)), 'wrap' if wrap else 'edge'); at = lambda i, j: q[m + i:m + i + h, m + j:m + j + w]
    gy, gx = (at(1, 0) - at(-1, 0)) * ppm / 2, (at(0, 1) - at(0, -1)) * ppm / 2; L = np.array((-.42, .60, .68)); L /= np.linalg.norm(L); n = np.sqrt(gx * gx + gy * gy + 1)
    lam = np.clip((-gx * L[0] - gy * L[1] + L[2]) / n, 0, 1.6) / L[2]; sh = np.zeros((h, w)); f = np.hypot(L[0], L[1])
    for t in range(1, deep): sh = np.maximum(sh, at(round(t * L[1] / f), round(t * L[0] / f)) - z - t / ppm * L[2] / f)
    sh = np.clip(sh * ppm * .8, 0, 1); hole = np.clip((blur(z, ppm * .14, wrap) - z) / .09, 0, 1)
    under = blur(np.clip(at(3, 0) - z, 0, .3) * 6, 2, wrap); run = np.zeros((h, w)); s = np.zeros(w); drip = noise(h, w, seed + 7, 9, (.08, 1), 1.0)
    for y in range(h - 1, -1, -1): s = np.maximum(s * (1 - 1.1 / ppm), np.clip(under[y] * 1.2, 0, 1)); run[y] = s       # what a ledge drips on the wall below it
    k = np.clip(dirt * (run * (.25 + 1.1 * drip) * .55 + hole * .45 + step(.50, .95, noise(h, w, seed + 8, 60, (.35, 1), 1.3)) * .22), 0, .85)
    c = lerp(c, c * np.array((.40, .39, .385)), k); return shade(c, (.50 + .50 * lam * (1 - .72 * sh)) * (1 - .38 * hole))
# ---- strips: painter(h, w) -> colour, roughness, opacity
def ones(h, w, v=1.0): return np.full((h, w), float(v))
def courses(h, w, seed, ch, cw, joint=.012, depth=.02, tones=(LIME, PALE), dirt=1.0, m=None, soft=1.4):
    y, x = grid(h, w); p = h / m if m else PPM; ny, nx = max(1, round(h / p / ch)), round(w / PPM / cw); a, b = h / ny, w / nx; r = np.floor(y / a).astype(int); u = x / b + .5 * (r % 2); i = np.floor(u).astype(int) % nx
    dx, dy = np.minimum(u % 1, 1 - u % 1) * b / PPM, np.minimum(y / a % 1, 1 - y / a % 1) * a / p; z = depth * np.minimum(step(0, joint * soft, dx), step(0, joint * soft, dy))
    t = rnd(nx * ny, seed)[r * nx + i]; c = lerp(tones[0], tones[1], np.clip(t * .6 + (noise(h, w, seed + 2, 60, (1, 1), 1.4) - .5) * 1.0 + .2, 0, 1)); return relief(z, c, p, True, seed, dirt), ones(h, w, .92), ones(h, w)
def lime(h, w): return courses(h, w, 201, .40, 1.05, .010, .010)
def rust(h, w): return courses(h, w, 211, .50, 1.35, .045, .055, soft=1.0)
def smooth(h, w): c = lerp(LIME, PALE, noise(h, w, 221, 90, (.6, 1), 1.6)); return relief(ones(h, w, 0), c, PPM, True, 221, .9), ones(h, w, .92), ones(h, w)
def slate(h, w):
    y, x = grid(h, w); a, b = h / round(h / (.14 * PPM)), w / round(w / (.22 * PPM)); r = np.floor(y / a).astype(int); u = x / b + .5 * (r % 2); i = np.floor(u).astype(int); t = rnd(4096, 231)[(r * 373 + i) % 4096]
    c = lerp((.215, .228, .250), (.345, .358, .380), np.clip(t * .7 + (noise(h, w, 232, 120) - .5) * .9 + .15, 0, 1)); s = 1 - .35 * np.exp(-(np.minimum(u % 1, 1 - u % 1) * b / .9) ** 2) - .30 * np.exp(-((1 - y / a % 1) * a / 1.3) ** 2)
    return shade(c, s), ones(h, w, .55), ones(h, w)
def seams(h, w, seed, col, wide, dark=.8, streak=.5):                    # sheets with standing seams or rolls that run up the slope
    y, x = grid(h, w); b = w / round(w / (wide * PPM)); g = x / b % 1; d = np.minimum(g, 1 - g) * b; i = np.floor(x / b).astype(int); t = rnd(1024, seed)[i % 1024]
    c = shade(full(h, w, col), .84 + .16 * t + .30 * (noise(h, w, seed + 1, 160, (.25, 1), 1.6) - .5)); c = lerp(c, full(h, w, np.array(col) * 1.35), step(.55, .85, noise(h, w, seed + 2, 40, (.10, 1), 1.2)) * streak)
    j = np.floor((y + h * rnd(1024, seed + 3)[i % 1024]) / h * 1).astype(int); e = np.abs((y + h * rnd(1024, seed + 3)[i % 1024]) % h - h / 2)
    return shade(c, 1 + .22 * np.exp(-((g * b - 1.0) / .8) ** 2) - dark * .55 * np.exp(-((g * b - 2.4) / 1.1) ** 2) - .25 * np.exp(-(e / 1.0) ** 2) + 0 * j), ones(h, w, .5), ones(h, w)
def zinc(h, w): return seams(h, w, 241, (.435, .455, .475), .62)
def lead(h, w): return seams(h, w, 251, (.375, .385, .385), .62, 1.0, .35)
def panes(h, w):                                                        # a roof or wall of glass between iron bars
    y, x = grid(h, w); b = w / round(w / (.62 * PPM)); d = np.minimum(x / b % 1, 1 - x / b % 1) * b; k = np.minimum(y / h * 2 % 1, 1 - y / h * 2 % 1) * h / 2; t = rnd(4096, 261)[(np.floor(x / b).astype(int) + 97 * np.floor(y / h * 2).astype(int)) % 4096]
    c = lerp((.24, .275, .285), (.42, .46, .455), np.clip(t * .5 + noise(h, w, 262, 200, (1, 1), 2) * .7, 0, 1)); bar = np.maximum(step(1.9, 1.0, d), step(1.6, .8, k)); return lerp(c, full(h, w, (.20, .215, .205)), bar), lerp(ones(h, w, .22)[..., None], ones(h, w, .7)[..., None], bar)[..., 0], ones(h, w)
def gravel(h, w): return lerp((.52, .47, .385), (.66, .61, .51), noise(h, w, 271, 26, (1, 1), .9)), ones(h, w, .97), ones(h, w)
def setts(h, w): e, who = scatter(h, w, 281, .20 * PPM, .8); return shade(lerp((.33, .325, .315), (.50, .49, .465), rnd(who.max() + 1, 282)[who]), .55 + .45 * step(.2, 2.0, e)), ones(h, w, .85), ones(h, w)
def plate(h, w):                                                        # riveted iron, painted; its colour comes from the tint
    y, x = grid(h, w); g = np.minimum(x / 80 % 1, 1 - x / 80 % 1) * 80; e = np.minimum(y, h - y); riv = np.hypot((x % 7) - 3.5, np.minimum(np.abs(y - 3.5), np.abs(h - 3.5 - y))); c = shade(full(h, w, (.72, .71, .69)), .84 + .22 * noise(h, w, 291, 70, (.4, 1), 1.4))
    return shade(c, 1 - .35 * np.exp(-(g / 1.0) ** 2) - .20 * np.exp(-((e - 7) / .9) ** 2) + .18 * np.exp(-(riv / 1.3) ** 2)), ones(h, w, .6), ones(h, w)
def frieze(h, w):                                                       # garlands between rosettes, .8 m high
    y, x = grid(h, w); p = h / .8; u = (x / PPM / 1.6) % 1; v = y / h; z = .02 * ((v < .1) | (v > .9)); sag = .62 - 1.1 * (u - .5) ** 2 * -1 - .27; r = np.hypot((np.minimum(u, 1 - u)) * 1.6, (v - .55) * .8)
    z = np.maximum(z, .09 * np.exp(-((v - (.34 + 1.35 * (u - .5) ** 2)) / .10) ** 2) * (.7 + .5 * noise(h, w, 301, 4))); z = np.maximum(z, .10 * step(.26, .16, r) * (.75 + .25 * np.cos(np.arctan2((v - .55) * .8, np.minimum(u, 1 - u) * 1.6) * 8)))
    return relief(z, lerp(LIME, PALE, noise(h, w, 302, 60)), p, True, 301, 1.0, 8), ones(h, w, .92), ones(h, w)
def cornice(h, w):                                                      # what one sees under and on a great cornice: modillions, dentils, mouldings; .9 m high
    y, x = grid(h, w); p = h / .9; v = y / h * .9; u = x / PPM % .62; z = .04 + .50 * step(.30, .62, v); z = np.where((v > .34) & (v < .60) & (np.abs(u - .31) < .11), .40, np.where((v > .34) & (v < .60), .10, z)); d = x / PPM % .20
    z = np.where((v > .17) & (v < .29), np.where(np.abs(d - .10) < .06, .13, .04), z); z = np.where(v < .06, .06, z); return relief(z * .5, lerp(LIME, PALE, noise(h, w, 312, 60)), p, True, 311, 1.0, 14), ones(h, w, .92), ones(h, w)
def flutes(h, w):                                                       # the shaft of a column, fluted
    y, x = grid(h, w); g = x / PPM % .24 / .24; z = .05 * np.sqrt(np.clip(1 - (2 * np.abs(g - .5) / .8) ** 2, 0, 1)); return relief(-z, lerp(LIME, PALE, noise(h, w, 322, 80, (.2, 1), 1.5)), PPM, True, 321, .8, 6), ones(h, w, .92), ones(h, w)
def tiles(h, w):                                                        # hollow tiles of the south, and with another tint any other
    y, x = grid(h, w); a, b = h / round(h / (.32 * PPM)), w / round(w / (.24 * PPM)); r = np.floor(y / a).astype(int); g = x / b % 1; t = rnd(4096, 331)[(r * 373 + np.floor(x / b).astype(int)) % 4096]
    c = lerp((.40, .27, .205), (.60, .425, .315), np.clip(t * .8 + (noise(h, w, 332, 70) - .5) * .8 + .1, 0, 1)); return shade(c, (.62 + .42 * np.sin(np.pi * g)) * (1 - .30 * np.exp(-((1 - y / a % 1) * a / 1.2) ** 2))), ones(h, w, .88), ones(h, w)
def brick(h, w): c, r, o = courses(h, w, 341, .075, .24, .010, .006, ((.40, .235, .185), (.56, .345, .265))); return c, r, o
def baluster(h, w):                                                     # a stone balustrade a metre high, open between the balusters
    y, x = grid(h, w); v = y / h; g = np.abs(x / PPM % .30 - .15); prof = .05 + .045 * np.exp(-((v - .38) / .13) ** 2) + .03 * (np.abs(v - .74) < .03); rail = (v > .84) | (v < .13); post = x / PPM % 3.2 < .34; on = rail | (g < prof) | post
    z = np.where(rail, .10, np.where(post, .11, .08 * np.sqrt(np.clip(1 - (g / prof) ** 2, 0, 1)))); return relief(np.where(on, z, -.1), lerp(LIME, PALE, noise(h, w, 352, 60)), h / 1.0, True, 351, .8, 6), ones(h, w, .92), on * 1.0
def railing(h, w):                                                      # wrought iron before a French window, a metre high
    y, x = grid(h, w); v = y / h; X = x / PPM; t = .55 * PPM / W; g = np.abs(X % .15 - .075); u = X % .60; ring = np.abs(np.hypot((u - .30), (v - .46) * 1.0) - .16); on = (v > .93) | (np.abs(v - .80) < .022) | (np.abs(v - .12) < .022) | (g < .016) | (ring < .022) | (np.abs(np.abs(u - .30) - np.abs(v - .46) * .8) < .02) & (np.abs(v - .46) < .3)
    return shade(full(h, w, IRON), 1 + .5 * noise(h, w, 361, 8)), ones(h, w, .5), on * 1.0
def lattice(h, w):                                                      # iron girder: two chords and crossed bars, two metres and as long; colour from the tint
    y, x = grid(h, w); v, u = y / h, x / PPM % 1.6 / 1.6; d = np.minimum(np.abs(u - v), np.abs(1 - u - v)); on = (v < .085) | (v > .915) | (d < .055) | (np.minimum(u, 1 - u) < .035); c = shade(full(h, w, (.72, .71, .69)), .82 + .2 * noise(h, w, 371, 30) - .22 * ((d > .032) & (d < .055)) - .2 * (np.minimum(np.abs(v - .085), np.abs(v - .915)) < .012))
    return c, ones(h, w, .6), on * 1.0
def tracery(h, w):                                                      # an open gallery of pointed arches, stone, 3 m high
    y, x = grid(h, w); p = h / 3.0; X, Y = x / PPM % 1.28 - .64, y / p; R = .92; head = np.maximum(np.hypot(X + R - .50, Y - 1.75), np.hypot(X - R + .50, Y - 1.75)) < R; open_ = ((np.abs(X) < .50) & (Y < 1.75) & (Y > .25)) | (head & (Y >= 1.75)); eye = np.hypot(np.abs(X) - .64, Y - 2.55) < .17
    on = ~(open_ | eye); d = blur(on * 1.0, 1.6); return relief(.12 * d, lerp(LIME, PALE, noise(h, w, 382, 60)), p, True, 381, 1.0, 8), ones(h, w, .92), on * 1.0
def turf(h, w): return lerp((.225, .265, .125), (.36, .385, .19), noise(h, w, 391, 18, (1, 1), 1.0) * .6 + noise(h, w, 392, 160) * .4), ones(h, w, .97), ones(h, w)
def chalk(h, w): return courses(h, w, 401, .40, .95, .010, .008, ((.80, .785, .745), (.885, .875, .845)), .55)         # white stone that rain keeps clean
def scales(h, w):                                                       # a dome's skin of white stone, laid like tiles
    y, x = grid(h, w); a, b = h / round(h / (.42 * PPM)), w / round(w / (.62 * PPM)); r = np.floor(y / a).astype(int); u = x / b + .5 * (r % 2); f = y / a % 1; c = lerp((.76, .75, .715), (.885, .875, .845), rnd(4096, 411)[(r * 373 + np.floor(u).astype(int)) % 4096]); return shade(c, (1 - .42 * np.exp(-((1 - f) * a / 1.4) ** 2)) * (1 - .22 * np.exp(-(np.minimum(u % 1, 1 - u % 1) * b / 1.0) ** 2))), ones(h, w, .85), ones(h, w)
# name, metres, rows, painter
STRIPS = [('lime', 2.4, 96, lime), ('rust', 2.0, 80, rust), ('smooth', 1.2, 48, smooth), ('slate', 1.68, 68, slate), ('zinc', 1.2, 48, zinc), ('lead', 1.2, 48, lead), ('panes', 1.24, 48, panes), ('gravel', .8, 32, gravel), ('setts', 1.0, 40, setts), ('plate', .8, 32, plate), ('flutes', 1.0, 40, flutes), ('tiles', 1.28, 52, tiles), ('brick', 1.2, 48, brick), ('turf', .8, 32, turf), ('chalk', 1.6, 64, chalk), ('scales', 1.68, 68, scales),
          ('frieze', .8, 48, frieze), ('cornice', .9, 56, cornice), ('baluster', 1.0, 60, baluster), ('railing', 1.0, 60, railing), ('lattice', 1.6, 80, lattice), ('tracery', 3.0, 108, tracery)]
CUT = {'baluster', 'railing', 'lattice', 'tracery'}

# ---- cells
class Cell:
    """A thing on a wall, w x h metres: every texel has a height, a colour, roughness and opacity."""
    def __init__(s, w, h, dpm=DPM, col=LIME, z=0.0, seed=1):
        s.w, s.h, s.p = w, h, dpm; n, m = round(h * dpm), round(w * dpm); y, x = grid(n, m); s.X, s.Y = x / m * w, y / n * h; s.z = np.full((n, m), float(z)); s.c = lerp(np.array(col) * .97, np.array(col) * 1.12, noise(n, m, seed, 40)); s.r = np.full((n, m), .92); s.o = np.ones((n, m)); s.seed = seed; s.flat = np.zeros((n, m), bool)
    def put(s, on, z=None, col=None, rough=None, add=False):
        if z is not None: s.z = np.where(on, s.z + z if add else z, s.z)
        if col is not None: s.c = np.where(on[..., None], np.asarray(col, float), s.c)
        if rough is not None: s.r = np.where(on, rough, s.r)
        return s
    def box(s, x0, y0, x1, y1): return (s.X >= x0) & (s.X < x1) & (s.Y >= y0) & (s.Y < y1)
    def round(s, cx, y0, r, y1): return ((np.abs(s.X - cx) < r) & (s.Y >= y0) & (s.Y < y1)) | (np.hypot(s.X - cx, s.Y - y1) < r) & (s.Y >= y1)        # an opening with a round head that springs at y1
    def ogive(s, cx, y0, r, y1, k=1.35): R = r * k * 1.0; return (s.Y >= y0) & (((np.abs(s.X - cx) < r) & (s.Y < y1)) | (s.Y >= y1) & (np.hypot(s.X - cx + (R - r), s.Y - y1) < R) & (np.hypot(s.X - cx - (R - r), s.Y - y1) < R))
    def glass(s, on, dx, dy, x0=0.0, y0=0.0, bar=.04, frame=WHITE, z=-.22, curtain=0.0):
        """Panes with bars between them, a dark room behind and a little sky in them."""
        rim = on & ~np.roll(np.roll(on, 3, 0) & np.roll(on, -3, 0) & np.roll(on, 3, 1) & np.roll(on, -3, 1), 0, 0); u, v = (s.X - x0) / dx, (s.Y - y0) / dy; bars = (np.abs(u - np.round(u)) * dx < bar / 2) | (np.abs(v - np.round(v)) * dy < bar / 2); i = (np.floor(u) * 7 + np.floor(v) * 13).astype(int)
        g = lerp(GLASS, (.27, .30, .315), np.clip((s.Y / s.h) * .55 + (rnd(997, s.seed + 3)[i % 997] - .5) * .5 + (noise(*s.z.shape, s.seed + 4, 60) - .5) * .5, 0, 1)); g = lerp(g, full(*s.z.shape, (.50, .48, .43)), curtain * (np.abs((s.X - s.w / 2) / s.w) > .16))
        s.put(on, z - .05, None, .12); s.c = np.where(on[..., None], g, s.c); s.put(on & (bars | rim), z, frame, .6); return s
    def done(s, dirt=1.0): return np.clip(relief(s.z, s.c, s.p, False, s.seed, dirt), 0, 1), s.r, s.o
def ledge(c, y, t=.12, z=.14, x0=0.0, x1=None): return c.put(c.box(x0, y, c.w if x1 is None else x1, y + t), z)
def sash(w, h, top='flat', shut=0, seed=1, frame=WHITE, wide=.16):
    """A tall French window in a moulded frame of stone. top: flat, ledge, gable, bow. shut: 1 louvred shutters folded back in the opening, 2 closed."""
    c = Cell(w, h, seed=seed); up = {'flat': .14, 'ledge': .42, 'gable': .72, 'bow': .66}[top]; a, b = wide, w - wide; T = h - up; c.put(c.box(0, 0, w, T + wide), .05); c.put(c.box(.05, 0, w - .05, T + wide - .05), .085); c.glass(c.box(a, .06, b, T), (b - a) / 2, (T - .06) / 4, a, .06, .055, frame, curtain=.5 * (seed % 2)); c.put(c.box(0, 0, w, .06), .10)
    if shut:
        for x0, x1 in (((a, a + (b - a) * .5), (a + (b - a) * .5, b)) if shut == 2 else ((a, a + .17), (b - .17, b))): q = c.box(x0 + .01, .07, x1 - .01, T); c.put(q, -.06 + .03 * ((c.Y / .075) % 1), lerp((.52, .53, .50), (.62, .62, .58), noise(*c.z.shape, seed + 5, 30)), .7)
    if top != 'flat': c.put(c.box(0, T + wide, w, T + wide + .10), .04); ledge(c, T + wide + .10, .12, .20)
    if top in ('ledge', 'gable', 'bow'): [c.put(c.box(x, T - .12, x + .13, T + wide + .10), .16) for x in (.01, w - .14)]
    if top == 'gable': e = (T + wide + .20) + (h - T - wide - .24) * (1 - np.abs(c.X - w / 2) * 2 / w); c.put((c.Y > T + wide + .2) & (c.Y < e), .06); c.put((c.Y > e - .10) & (c.Y < e + .02) & (c.Y > T + wide + .2), .22); c.o = np.where(c.Y > e + .02, 0, c.o)
    if top == 'bow': R = (w * w / 4 + .30 ** 2) / .60; yc = h - R - .01; d = np.hypot(c.X - w / 2, c.Y - yc); c.put((c.Y > T + wide + .2) & (d < R), .06); c.put((c.Y > T + wide + .2) & (d < R) & (d > R - .11), .22); c.o = np.where((c.Y > T + wide + .22) & (d > R), 0, c.o)
    if top == 'flat': c.put(c.box(w / 2 - .11, T - .02, w / 2 + .11, h), .15)
    return c.done()
def arched(w, h, seed=1, dx=.42, dy=.55, frame=(.42, .42, .38), rim=.20, key=True, z=-.30, fill=None, dpm=DPM):
    """A great round-headed window or, with fill, a dark arch."""
    c = Cell(w, h, dpm, seed=seed); r = w / 2; y1 = h - r; c.o = np.where(c.round(r, -1, r, y1), 1.0, 0.0); c.put(c.round(r, -1, r, y1), .06); c.put(c.round(r, -1, r - .06, y1), .10); q = c.round(r, 0, r - rim, y1)
    if fill is None: n = max(2, 2 * round((w - 2 * rim) / dx / 2)); c.glass(q, (w - 2 * rim) / n, dy, rim, 0, .05, frame, z)
    else: c.put(q, -.5, lerp(np.array(fill) * .6, np.array(fill) * 1.3, c.Y / h), .9)
    if key: c.put(c.box(r - .16, h - rim - .12, r + .16, h), .20)
    return c.done()
def shopfront(kind, seed):                                              # 3.6 x 3.6 m between two piers: board above, glass, a sill of wood
    c = Cell(3.6, 3.6, 50, seed=seed); col = [(.17, .23, .18), (.33, .10, .085), (.19, .17, .145), (.12, .15, .22)][kind]; c.put(c.box(.18, 0, 3.42, 3.42), -.06, col, .6); c.put(c.box(.18, 2.72, 3.42, 3.36), .06, np.array(col) * 1.1, .6); c.put(c.box(.12, 3.36, 3.48, 3.46), .20, np.array(col) * 1.15)
    for x in (.26, 3.10): c.put(c.box(x, .0, x + .24, 2.72), .03, np.array(col) * 1.1)
    door = [2.05, .56, 1.30, 2.05][kind]; q = c.box(.56, .62, 3.04, 2.62); c.glass(q, 1.24, 1.45, .56, .62, .06, np.array(col) * 1.2, -.12); g = noise(*c.z.shape, seed + 9, 12); c.c = np.where((q & (c.Y < 1.35) & (c.r < .2))[..., None], lerp(c.c, lerp((.30, .22, .14), (.62, .52, .36), g), .55), c.c)      # the goods
    c.glass(c.box(door, .05, door + .92, 2.62), .92, 1.9, door, .75, .09, np.array(col) * 1.25, -.30); c.put(c.box(door + .02, .05, door + .90, .70), -.24, np.array(col) * 1.1)
    X = (c.X - .62) / .23; L = rnd(16, seed + 2); on = (c.Y > 2.90) & (c.Y < 3.18) & (X > 1) & (X < 9) & (X % 1 < .72) & ((np.abs(X % 1 - .14) < .13) | (np.abs(c.Y - 3.04 - .12 * np.sign(L[np.clip(X.astype(int), 0, 15)] - .5)) < .04) | (np.abs(X % 1 - .58) < .13) & (L[np.clip(X.astype(int) + 5, 0, 15)] > .4)); c.put(on, .08, (.66, .56, .30))        # gilded letters nobody can read
    if kind in (1, 2): e = (c.Y > 2.10) & (c.Y < 2.74); s_ = (np.floor(c.X / .30) % 2)[..., None]; c.put(e & (c.X > .10) & (c.X < 3.50), .30 - .32 * (c.Y - 2.1) / .64 + .06); c.c = np.where((e & (c.X > .10) & (c.X < 3.50))[..., None], (np.array((.62, .59, .52)) * s_ + np.array([(.45, .15, .12), (.27, .32, .26)][kind - 1]) * (1 - s_)), c.c)
    return c.done(.8)
def coach(w=3.0, h=4.4):                                                # porte-cochere: carved leaves under a round head
    c = Cell(w, h, 56, seed=61); r = w / 2; y1 = h - r; c.put(c.round(r, 0, r - .06, y1), .12); q = c.round(r, 0, r - .34, y1); G = (.18, .235, .19); c.put(q, -.42, G, .6); c.glass(q & (c.Y > 3.0), .30, 3, .3, 3, .05, G, -.42)
    for x0 in (.42, r + .06):
        for y0, y1_ in ((.22, 1.05), (1.18, 2.15), (2.28, 2.86)): c.put(c.box(x0, y0, x0 + r - .50, y1_), -.38); c.put(c.box(x0 + .09, y0 + .09, x0 + r - .59, y1_ - .09), -.35)
    c.put(c.box(r - .03, 0, r + .03, 2.95), -.33, G); c.put(c.box(.34, 2.92, w - .34, 3.04), -.30, G); c.put(c.box(r - .20, h - .42, r + .20, h), .24); return c.done()
def dormer(w=1.6, h=2.4, bow=True):                                     # the window in a mansard: a little stone or zinc front
    c = Cell(w, h, 64, (.50, .505, .50) if bow else PALE, seed=71); c.put(c.box(.12, 0, w - .12, h), .08); T = h - .62; c.glass(c.box(.34, .12, w - .34, T), (w - .68) / 2, (T - .12) / 3, .34, .12, .055); c.put(c.box(.24, 0, .34, T + .1), .14); c.put(c.box(w - .34, 0, w - .24, T + .1), .14)
    if bow: R = .98; d = np.hypot(c.X - w / 2, c.Y - (h - R)); c.put(c.Y > T + .16, .06); c.put((d < R) & (d > R - .12) & (c.Y > T), .22); c.o = np.where((d > R) & (c.Y > T + .1) | (c.Y <= T + .1) & (np.abs(c.X - w / 2) > w / 2 - .10), 0, 1.0)
    else: e = T + .2 + (h - T - .2) * (1 - np.abs(c.X - w / 2) * 2 / w); ledge(c, T + .10, .10, .22); c.put((c.Y > e - .10) & (c.Y > T + .2), .22); c.o = np.where((c.Y > e) & (c.Y > T + .2) | (c.Y <= T + .1) & (np.abs(c.X - w / 2) > w / 2 - .10), 0, 1.0)
    return c.done()
def oeil(w=1.7, h=1.9):                                                 # the round one, in a frame of lead with scrolls
    c = Cell(w, h, 64, (.43, .44, .44), seed=81); d = np.hypot((c.X - w / 2), (c.Y - h * .52)); c.put(d < .80, .10); c.put((d < .74) & (d > .56), .20); c.glass(d < .54, .36, .36, w / 2, h * .52, .05); c.put(c.box(w / 2 - .16, h - .28, w / 2 + .16, h), .24); c.o = np.where((d < .80) | c.box(.10, 0, w - .10, .30) | c.box(w / 2 - .22, h * .8, w / 2 + .22, h), 1.0, 0); return c.done()
def statue(w=1.5, h=3.2, niche=True):
    c = Cell(w, h, seed=91); m = w / 2; k = h / 3.2
    if niche: c.put(c.round(m, .30 * k, w * .40, h - w * .46), -.30, np.array(LIME) * .62); c.put(c.box(0, 0, w, .22 * k), .16)
    y = (c.Y - .30 * k) / (2.25 * k); half = np.where(y < .82, .15 + .13 * np.exp(-((y - .62) / .20) ** 2) + .12 * np.exp(-(y / .16) ** 2), 0) * k; body = (y > 0) & (y < .84) & (np.abs(c.X - m - .03 * np.sin(y * 7)) < half); head = np.hypot(c.X - m, (c.Y - .30 * k - 2.08 * k)) < .125 * k
    fold = .018 * np.sin(c.X * 34 + 2.5 * np.sin(y * 5)); c.put(body, .10 + fold * .5 + .12 * np.sqrt(np.clip(1 - ((c.X - m) / np.maximum(half, .05)) ** 2, 0, 1)) - (0 if niche else .0), PALE); c.put(head, .22, PALE); c.o = c.o if niche else np.where(body | head | (c.Y < .30 * k), 1.0, 0); return c.done(.8)
def carved(w=4.0, h=2.6, seed=101, frame=True, crowd=1.0):               # a relief with many figures
    c = Cell(w, h, 48, seed=seed); r = np.random.default_rng(seed); n = int(w * 3.4 * crowd); Z = np.full(c.z.shape, -.10)
    for i in np.argsort(r.random(n)): x = w * (i + .5) / n + r.uniform(-.1, .1); t = h * r.uniform(.66, .84); y = (c.Y - .12) / t; hw = .10 + .07 * np.exp(-((y - .66) / .2) ** 2) + .05 * np.exp(-(y / .2) ** 2); b = (y > 0) & (y < .84) & (np.abs(c.X - x - r.uniform(-.18, .18) * (y - .4)) < hw); q = np.hypot(c.X - x, c.Y - .12 - t * .92) < .095; Z = np.where(b | q, np.maximum(Z, .04 + r.uniform(0, .08) + .03 * np.sin(c.X * 40 + i)), Z)
    c.z = Z
    if frame: [c.put(q, .12) for q in (c.box(0, 0, w, .12), c.box(0, h - .12, w, h), c.box(0, 0, .12, h), c.box(w - .12, 0, w, h))]
    return c.done()
def group(w=5.0, h=8.6, seed=181):                                      # a great group of figures one above the other, a winged one on top, standing free of the wall
    c = Cell(w, h, 32, PALE, -1.0, seed=seed); r = np.random.default_rng(seed); m = w / 2; Z = np.full(c.z.shape, -1.0)
    def man(x, y0, t, lean, z, wide=1.0):
        nonlocal Z
        y = (c.Y - y0) / t; hw = wide * t * (.085 + .05 * np.exp(-((y - .70) / .13) ** 2) + .05 * np.exp(-(y / .22) ** 2)); X = c.X - x - lean * t * y; b = (y > 0) & (y < .85) & (np.abs(X) < hw); q = np.hypot(X, c.Y - y0 - t * .93) < t * .062; Z = np.maximum(Z, np.where(b, z + .5 * hw * np.sqrt(np.clip(1 - (X / hw) ** 2, 0, 1)) + .03 * np.sin(X * 26 / t * 3 + 4 * y), -1)); Z = np.maximum(Z, np.where(q, z + .25, -1))
        for s_, up in ((-1, r.uniform(.35, 1.1)), (1, r.uniform(-.2, .9))): u, v = X * s_ - t * .11, c.Y - y0 - t * .78; d = np.abs(v - u * up); Z = np.maximum(Z, np.where((u > 0) & (u < t * .30) & (d < t * .035), z + .12, -1))
    for i in range(6): man(w * (.12 + .152 * i), .55 + .25 * (i % 2), h * r.uniform(.36, .46), r.uniform(-.12, .12), .30, 1.15)
    for i in range(4): man(w * (.24 + .175 * i), h * .27, h * .40, r.uniform(-.15, .15), .12)
    man(m, h * .46, h * .50, .06, .10, 1.1)
    for s_ in (-1, 1): u, v = (c.X - m) * s_, c.Y - h * .80; Z = np.maximum(Z, np.where((u > .1) & (u < w * .40) & (v < u * .62 + .1) & (v > u * .62 - .95 + .3 * u + .12 * np.sin(u * 9)), .16 + .05 * np.sin((u + v) * 16), -1))      # wings
    c.z = Z; c.put(c.box(0, 0, w, .6), .45); c.o = np.where(c.z > -.9, 1.0, 0); c.z = np.maximum(c.z, -.15); return c.done(1.1)
def shield(d=1.9): c = Cell(d, d, 64, seed=191); r = np.hypot(c.X - d / 2, c.Y - d / 2) / (d / 2); c.put(r < 1, .12); c.put(r < .84, .05); c.put(r < .30, .16 - .2 * r); c.put((r < .74) & (r > .42) & (np.sin(np.arctan2(c.Y - d / 2, c.X - d / 2) * 16) > 0), .09); c.o = np.where(r < 1, 1.0, 0); return c.done()
def clock(d=2.6, stone=True):
    c = Cell(d, d, 72, seed=111); r = np.hypot(c.X - d / 2, c.Y - d / 2) / (d / 2); a = np.arctan2(c.X - d / 2, c.Y - d / 2) / (2 * np.pi) % 1; c.put(r < 1, .10); c.put(r < .84, .0, (.80, .79, .73), .4); c.put((r < .78) & (r > .60) & (np.abs((a * 12 + .5) % 1 - .5) < .07), .0, IRON); c.put((r < .82) & (r > .79), 0, IRON)
    for ang, L, wd in ((.86, .44, .075), (.20, .66, .05)): u = (c.X - d / 2) * np.sin(ang * 2 * np.pi) + (c.Y - d / 2) * np.cos(ang * 2 * np.pi); v = np.abs((c.X - d / 2) * np.cos(ang * 2 * np.pi) - (c.Y - d / 2) * np.sin(ang * 2 * np.pi)); c.put((u > -.12) & (u < L * d / 2) & (v < wd * d / 3.0), .01, IRON)
    c.o = np.where(r < 1, 1.0, 0); return c.done(.3)
def lancet(w=2.4, h=6.6, seed=121, lights=2, louvre=False):              # a pointed window: lights, a rose over them; or a belfry's opening with sloping boards
    c = Cell(w, h, 48, seed=seed); r = w / 2; y1 = h - r * 1.62; c.o = np.where(c.ogive(r, -1, r, y1), 1.0, 0); c.put(c.ogive(r, -1, r, y1), .10); c.put(c.ogive(r, -1, r - .10, y1), .02); c.put(c.ogive(r, 0, r - .20, y1), .06); q = c.ogive(r, .1, r - .30, y1); lead_ = (.105, .115, .135)
    if louvre: c.put(q, -.5 + .30 * ((c.Y / .42) % 1), lerp((.16, .16, .16), (.34, .34, .33), (c.Y / .42) % 1), .8); [c.put(q & (np.abs(c.X - w * (i + 1) / (lights)) < .10), .0) for i in range(lights - 1)]; return c.done()
    c.put(q, -.20, lead_, .35); t = noise(*c.z.shape, seed + 3, 7, (1, 1), .8); c.c = np.where(q[..., None], lerp((.075, .085, .11), (.20, .20, .235), t), c.c); n = lights; e = (w - .6) / n
    open_ = np.zeros(c.z.shape, bool)
    for i in range(n): open_ |= c.ogive(.30 + e * (i + .5), .1, e / 2 - .07, y1 - .1)
    c.put(q & ~open_ & (c.Y < y1 + e * .45), -.02, LIME)
    R = (w - .6) * .27; d = np.hypot(c.X - r, c.Y - (y1 + R * .95)); c.put(q & (np.abs(d - R) < .08), -.02, LIME); c.put(q & (d < R) & (np.abs(np.sin(np.arctan2(c.Y - (y1 + R * .95), c.X - r) * 3)) < .10), -.04, LIME); return c.done()
def rose(d=10.0):                                                       # a great rose of twenty-four rays in a carved ring
    c = Cell(d, d, 24, seed=131); r = np.hypot(c.X - d / 2, c.Y - d / 2) / (d / 2); a = np.arctan2(c.Y - d / 2, c.X - d / 2); c.put(r < 1, .2); c.put(r < .97, .05); q = r < .90; t = noise(*c.z.shape, 133, 5, (1, 1), .7); c.z = np.where(q, -.30, c.z); c.c = np.where(q[..., None], lerp((.075, .080, .115), (.20, .165, .215), t), c.c); c.r = np.where(q, .35, c.r)
    ray = lambda n, w, o=0: np.abs(((a / (2 * np.pi) * n + o) % 1) - .5) / n * 2 * np.pi * r * d / 2 < w; Z = [(r < .16) & (r > .12), (r < .53) & (r > .50), (r < .18) & (r > .12)] + [(r > .15) & (r < .52) & ray(12, .085), (r > .50) & (r < .90) & ray(24, .085)]
    for n, r0, k in ((12, .455, .045), (24, .80, .062)): th = (np.floor(a / (2 * np.pi) * n + .5 * 0) + .5) / n * 2 * np.pi; e = np.hypot(r * np.cos(a) - r0 * np.cos(th), r * np.sin(a) - r0 * np.sin(th)); Z.append((np.abs(e - k) < .012) & (r > .3))
    for q in Z: c.put(q, .0, LIME)
    c.o = np.where(r < 1, 1.0, 0); return c.done(.7)
def portal(w=8.4, h=9.6, seed=141):                                      # a gothic doorway: rows of saints, arches one within the other, the carved field over two doors
    c = Cell(w, h, 26, seed=seed); r = w / 2; y1 = h - r * 1.36; n = 5
    c.o = np.where(c.ogive(r, -1, r, y1, 1.2), 1.0, 0); c.put(c.ogive(r, -1, r, y1, 1.2), .25)
    for i in range(1, n + 1): q = c.ogive(r, 0, r - .36 * i, y1, 1.2); c.put(q, .25 - .24 * i + .10 * (np.sin(c.Y * 9) > 0) * (c.Y > y1), np.array(LIME) * (1 - .07 * i))
    in_ = r - .36 * n; q = c.ogive(r, 0, in_, y1, 1.2); c.put(q, -1.2); f = q & (c.Y > y1 - .3); c.z = np.where(f, -1.1 + .16 * noise(*c.z.shape, seed + 1, 4, (1, .7), .8) * (np.sin(c.Y * 5.2) > -.8), c.z); d = q & (c.Y < y1 - .55) & (np.abs(c.X - r) > .18); c.put(d, -1.4, (.17, .115, .080)); c.put(d & (np.abs(np.abs(c.X - r) - in_ / 2) < .04), -1.36, (.10, .08, .06))
    for i in range(n - 1):
        for s in (-1, 1): x = r + s * (r - .36 * (i + .6)); y = c.Y - 2.2; c.put((np.abs(c.X - x) < .13) & (y > 0) & (y < y1 - 3.0), .22 - .24 * i, PALE); c.put((np.abs(c.X - x) < .16) & (c.Y < 2.0), .16 - .24 * i)
    return c.done()
def pilaster(w=1.2, h=9.0, capital=True, flute=True):                    # base, shaft, capital with leaves; stretched to what is wanted
    c = Cell(w, h, 40, seed=151); c.z[:] = .0; c.put(c.box(.12, .45, w - .12, h - 1.2), .10)
    if flute: c.put(c.box(.18, .6, w - .18, h - 1.35), -.05 * np.sqrt(np.clip(np.sin((c.X - .18) / (w - .36) * np.pi * 5) ** 2, 0, 1)), add=True)
    ledge(c, 0, .22, .16); ledge(c, .22, .22, .13, .05, w - .05); y = (c.Y - (h - 1.2)) / 1.2
    c.put(c.box(.08, h - 1.2, w - .08, h - .15), .13 + .06 * np.clip(np.sin(c.X / w * np.pi * 6), 0, 1) * (np.abs((y * 2) % 1 - .6) < .35) + .05 * np.clip(y, 0, 1)); ledge(c, h - .16, .16, .22); return c.done()
def capital(w=1.6, h=1.6):                                              # wrapped round the head of a column
    c = Cell(w, h, 48, seed=161); y = c.Y / h; c.z = .05 + .10 * np.clip(np.sin(c.X / w * np.pi * 8 + np.pi * (y > .42)), 0, 1) * np.clip(np.sin(((y * 2.35) % 1) * np.pi), 0, 1) + .08 * y; c.put(c.Y > h - .20, .22); c.put(c.Y < .10, .10); return c.done()
def bay(w=3.0, h=3.6, seed=171):                                        # a piece of plain wall with a small square window: courts, back sides, attics
    c = Cell(w, h, 40, seed=seed); c.glass(c.box(w / 2 - .5, 1.0, w / 2 + .5, 2.7), .5, .57, w / 2 - .5, 1.0, .06); c.put(c.box(w / 2 - .62, .86, w / 2 + .62, 1.0), .10); return c.done()
def flatcell(col):                                                     # large, so that from afar no neighbour's colour runs into it
    return lambda: (full(64, 64, col).copy(), ones(64, 64, .9), ones(64, 64))
CELLS = [('sash', 1.5, 2.6, lambda: sash(1.5, 2.6, 'flat', 1, 1)), ('sash2', 1.5, 2.6, lambda: sash(1.5, 2.6, 'flat', 2, 2)), ('sash3', 1.5, 2.6, lambda: sash(1.5, 2.6, 'flat', 0, 3)), ('ledge', 1.6, 2.9, lambda: sash(1.6, 2.9, 'ledge', 1, 4)), ('gable', 1.9, 3.3, lambda: sash(1.9, 3.3, 'gable', 0, 6, wide=.24)),
         ('bow', 1.9, 3.3, lambda: sash(1.9, 3.3, 'bow', 0, 5, wide=.24)), ('small', 1.3, 1.5, lambda: sash(1.3, 1.5, 'flat', 0, 7)), ('arched', 2.2, 4.4, lambda: arched(2.2, 4.4, 11)), ('great', 4.0, 6.4, lambda: arched(4.0, 6.4, 12, .5, .62, rim=.34, dpm=48)), ('arch', 3.0, 4.8, lambda: arched(3.0, 4.8, 13, rim=.30, fill=(.055, .052, .05), dpm=48)), ('coach', 3.0, 4.4, coach),
         *((f'shop{i + 1}', 3.6, 3.6, lambda i=i: shopfront(i, 40 + i)) for i in range(4)), ('dormer', 1.6, 2.4, dormer), ('dormer2', 1.6, 2.4, lambda: dormer(bow=False)), ('oeil', 1.7, 1.9, oeil), ('niche', 1.5, 3.2, statue), ('statue', 1.1, 2.7, lambda: statue(1.1, 2.7, False)), ('carved', 4.0, 2.6, carved), ('crowd', 6.0, 1.4, lambda: carved(6.0, 1.4, 105, False, 1.3)),
         ('clock', 2.6, 2.6, clock), ('lancet', 2.4, 6.6, lancet), ('lancet1', 1.4, 5.2, lambda: lancet(1.4, 5.2, 122, 1)), ('louvre', 2.4, 8.4, lambda: lancet(2.4, 8.4, 123, 2, True)), ('rose', 10.0, 10.0, rose), ('portal', 8.4, 9.6, portal), ('pilaster', 1.2, 9.0, pilaster), ('capital', 1.6, 1.6, capital), ('group', 5.0, 8.6, group), ('shield', 1.9, 1.9, shield), ('bay', 3.0, 3.6, bay), ('white', 1.0, 1.0, flatcell((1, 1, 1))), ('dark', .5, .5, flatcell((.05, .05, .05)))]
SIZES = {'group': 32, 'great': 48, 'arch': 48, 'coach': 56, 'portal': 26, 'rose': 24, 'pilaster': 40, 'carved': 48, 'crowd': 48, 'lancet': 48, 'lancet1': 48, 'louvre': 48, 'capital': 48, 'bay': 40, 'clock': 72, 'shop1': 50, 'shop2': 50, 'shop3': 50, 'shop4': 50, 'white': 64, 'dark': 64}
class Page:
    """One texture: strips across its whole width, cells above them. strips: (name, metres, rows, painter); cells: (name, w, h, painter); dpm: texels a metre of cells that do not have DPM."""
    def __init__(s, name, strips, cells, dpm={}):
        s.name, s.strips, s.cells, s.dpm, s.size, s._mean, s._cell = name, strips, cells, dpm, {n: (w, h) for n, w, h, _ in cells}, {}, {}; s.strip, s.cell, s.rows = s.layout()
    def layout(s):
        """Strips: name -> (first row, rows, metres); cells: name -> (x, y, w, h) in texels."""
        a_, c, y = {}, {}, 0
        for n, m, k, _ in s.strips: a_[n] = (y + PAD, k, m); y += k + 2 * PAD
        y = (y + 3) // 4 * 4; free = [(0, y, W)]                        # a skyline: the highest first, each where it lies lowest
        for n, w, h, _ in sorted(s.cells, key=lambda q: -q[2] * s.dpm.get(q[0], DPM)):
            d = s.dpm.get(n, DPM); a, b = round(w * d) + 8, round(h * d) + 8; best = None
            for x, _, _ in free:
                if x + a > W: continue
                top = max(v for u, v, l in free if u < x + a and u + l > x)
                if best is None or top < best[0]: best = (top, x)
            t, x = best; c[n] = (x + 4, t + 4, a - 8, b - 8); new = []
            for u, v, l in free:
                if u < x: new.append((u, v, min(l, x - u)))
                if u + l > x + a: q = max(u, x + a); new.append((q, v, u + l - q))
            free = sorted(new + [(x, t + b, a)])
        top = max(v for _, v, _ in free)
        if top > H: raise SystemExit(f'the page {s.name} is too small: {top} rows')
        return a_, c, top
    def mean(s, name):                                                  # what a strip looks like from afar, sRGB
        if name not in s._mean: c, _, o = next(f(k, W) for n, m, k, f in s.strips if n == name); s._mean[name] = (c * o[..., None]).sum((0, 1)) / max(o.sum(), 1)
        return s._mean[name]
    def painted(s, name):
        if name not in s._cell: s._cell[name] = next(f() for n, _, _, f in s.cells if n == name)
        return s._cell[name]
    def paint(s, folder):
        col = np.full((H, W, 4), .4); col[..., 3] = 1; srf = np.zeros((H, W, 4)); srf[:] = .9, 0, 1, 1
        for n, m, k, f in s.strips:
            y, _, _ = s.strip[n]; a, r, o = f(k, W); rows = np.arange(-PAD, k + PAD); rows = np.clip(rows, 0, k - 1) if n in CUT or n in ('frieze', 'cornice') else rows % k; col[y - PAD:y + k + PAD, :, :3] = a[rows]; col[y - PAD:y + k + PAD, :, 3] = o[rows]; srf[y - PAD:y + k + PAD, :, 0] = r[rows]
        for n, *_ in s.cells:
            x, y, w, h = s.cell[n]; a, r, o = (np.pad(q[:h, :w], ((4, 4 + max(0, h - q.shape[0])), (4, 4 + max(0, w - q.shape[1]))) + ((0, 0),) * (q.ndim - 2), 'edge') for q in s.painted(n)); at = slice(y - 4, y + h + 4), slice(x - 4, x + w + 4); col[at + (slice(3),)] = a; col[at + (3,)] = o; srf[at + (0,)] = r
        for n, q in (('base', col), ('surface', srf)): png(f'{folder}/{s.name}_{n}.png', (np.clip(q, 0, 1) * 255 + .5).astype(np.uint8))
        print(f'the page {s.name} is painted, {s.rows} rows used')
    def make(s):                                                        # run as a script, in Blender or without
        s.paint(os.getcwd() + '/out/assets/build')
        if 'bpy' in sys.modules or '--background' in sys.argv: import kit; kit.start(); kit.export_atlas(s.name, True)
PAGE = Page('stone', STRIPS, CELLS, SIZES)
if __name__ == '__main__': PAGE.make()
