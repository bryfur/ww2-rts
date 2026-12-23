# The surfaces of everything that is built: two pages for the whole family, painted here by numbers, no pictures from outside.
# Page 0 is timber and straw, page 1 masonry; a level of a model wears one page. Each is a trim sheet. Each material is a strip across the whole width and repeats sideways (U); upwards kit.Mesh cuts faces where a strip
# ends, so it repeats that way too. Windows and doors are single cells above the strips. All colours are sRGB, 0..1.
import numpy as np, zlib, struct, os, sys

W, H, PPM, PAD = 2048, 2048, 64, 8           # texels of a page; texels a metre; guard around each strip
DPM = 112                                   # texels a metre in cells

# ---- noise that repeats at its edges
def noise(h, w, seed, size, stretch=(1, 1), rough=1.6):
    """Smooth noise 0..1; `size` in texels is that of the largest lumps; `stretch` below 1 lengthens them (up, sideways)."""
    r = np.random.default_rng(seed)
    f = np.fft.rfft2(r.standard_normal((h, w)))
    fy, fx = np.fft.fftfreq(h)[:, None] / stretch[0], np.fft.rfftfreq(w)[None, :] / stretch[1]
    k = np.sqrt(fx * fx + fy * fy) * size
    n = np.fft.irfft2(f / (1 + k * k) ** (rough / 2 + 0.25), (h, w))
    n = (n - n.mean()) / (n.std() + 1e-9)
    return np.clip(0.5 + n * 0.22, 0, 1)
def lerp(a, b, t):
    t = np.asarray(t, float)
    return np.asarray(a, float) + (np.asarray(b, float) - np.asarray(a, float)) * (t[..., None] if t.ndim else t)
def step(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)
def grid(h, w): return np.meshgrid(np.arange(h) + 0.5, np.arange(w) + 0.5, indexing='ij')      # row 0 is the bottom
def shade(c, s): return c * np.asarray(s)[..., None]
def rnd(n, seed): return np.random.default_rng(seed).random(n)
def full(h, w, c): return np.broadcast_to(np.asarray(c, float), (h, w, 3))

# ---- materials: each returns colour (h, w, 3) and roughness (h, w)
def thatch(h, w, seed=1):
    y, x = grid(h, w)
    fibre = noise(h, w, seed, 5, (0.05, 1.0), 1.0)                      # stalks run down the slope
    clump = noise(h, w, seed + 1, 26, (0.35, 1.0), 1.4)
    course = h / round(h / (0.36 * PPM))
    wob = (noise(h, w, seed + 2, 60, (1, 1), 2) - 0.5) * 26 + (clump - 0.5) * 20
    p = ((y + wob) / course) % 1.0                                      # 0 at the butt ends of a course
    butt = np.exp(-(p / 0.16) ** 2) * (.45 + .8 * clump)
    age = noise(h, w, seed + 3, 260, (1, 0.8), 2.2)
    col = lerp((.40, .355, .285), (.68, .61, .475), np.clip(age * 0.9 + (fibre - .5) * 0.9 + 0.05, 0, 1))
    moss = step(.60, .80, noise(h, w, seed + 4, 90, (1, 1), 1.5) * 0.75 + clump * 0.3)
    col = lerp(col, full(h, w, (.375, .37, .25)), moss * 0.45)
    s = (0.72 + 0.5 * fibre) * (0.86 + 0.28 * clump) * (1 - 0.30 * butt) * (0.90 + 0.18 * p)
    return shade(col, s), np.full((h, w), .95)
def ridge(h, w): c, r = thatch(h, w, 9); return c * .88, r
def logs(h, w, seed=20, white=0.0, tall=0.27):
    y, x = grid(h, w)
    n = round(h / (tall * PPM)); t = h / n
    bow = (noise(8, w, seed, 300, (1, 1), 2)[0] - .5) * 10
    q = (y + bow) / t; i = np.floor(q).astype(int) % n; f = q % 1
    grain = noise(h, w, seed + 1, 7, (1.0, 0.035), 1.1)
    spot = noise(h, w, seed + 2, 120, (1, .4), 2)
    tone = rnd(n, seed + 3)[i]
    base = lerp((.33, .285, .235), (.50, .455, .39), np.clip(.25 + .4 * tone + (grain - .5) * 1.1 + (spot - .5) * .8, 0, 1))
    round_ = np.sqrt(np.clip(1 - (2 * f - 1) ** 2, 0, 1))
    gap = np.exp(-(np.minimum(f, 1 - f) / .07) ** 2)
    under = np.exp(-(np.where(f > .5, 1 - f, 1) / .16) ** 2)                 # the log above throws its shadow on the top of this one
    col = shade(base, (.50 + .55 * round_) * (1 + .2 * (f - .5)) * (1 - .45 * under))
    chink = shade(full(h, w, (.50, .47, .41)), .70 + .3 * noise(h, w, seed + 5, 10))       # clay and moss between the logs
    col = lerp(col, chink, gap * .55)
    if white:                                                           # limewash, thin and streaked, over the logs
        lime = shade(full(h, w, (.845, .835, .795)), (.74 + .27 * round_) * (.94 + .10 * grain) * (1 - .22 * under))
        bare = step(.70, .86, noise(h, w, seed + 6, 60, (1, .5), 1.2) * .7 + (1 - round_) * .22 + grain * .16)
        col = lerp(lime, col, np.clip(bare * .8, 0, 1) * white)
        col = shade(col, 1 - .10 * step(.5, .9, noise(h, w, seed + 7, 160, (.3, 1), 2)))
    return col, np.full((h, w), .9)
def boards(h, w, seed=30, wide=0.20, dark=(.29, .265, .235), light=(.485, .455, .405)):
    y, x = grid(h, w)
    n = round(w / (wide * PPM)); r = rnd(n, seed)
    edge = np.cumsum(.72 + .56 * r); edge = np.concatenate([[0], edge / edge[-1] * w])
    i = np.clip(np.searchsorted(edge, x[0]) - 1, 0, n - 1)
    d = np.minimum(x[0] - edge[i], edge[i + 1] - x[0])
    grain = noise(h, w, seed + 1, 6, (.03, 1), 1.1); spot = noise(h, w, seed + 2, 140, (.35, 1), 2)
    tone = rnd(n, seed + 4)[i]
    col = lerp(dark, light, np.clip(.12 + .62 * tone[None, :] + (grain - .5) * 1.1 + (spot - .5) * .7, 0, 1))
    s = 1 - .62 * np.exp(-(d / 1.5) ** 2) * (.5 + .5 * rnd(n, seed + 5)[i])
    return shade(col, np.broadcast_to(s, (h, w)) * (.9 + .2 * grain)), np.full((h, w), .88)
def plaster(h, w, seed=40, col=(.80, .785, .74), worn=.5):
    a, b = noise(h, w, seed, 200, (.6, 1), 2), noise(h, w, seed + 1, 14, (1, 1), 1.2)
    c = shade(full(h, w, col), .88 + .16 * a + .06 * (b - .5))
    off = step(.66, .74, noise(h, w, seed + 2, 90, (1, 1), 1.3)) * worn
    return lerp(c, shade(full(h, w, (.60, .545, .455)), .85 + .3 * b), off * .8), np.full((h, w), .92)
def brick(h, w, seed=50, mortar=(.56, .53, .47), tones=((.43, .20, .15), (.60, .33, .245))):
    y, x = grid(h, w)
    ch, cw = .077 * PPM, .27 * PPM                                      # old German and Polish format, 25 x 12 x 6.5 cm and joints
    ny = max(1, round(h / ch)); nx = round(w / cw); ch, cw = h / ny, w / nx
    r = np.floor(y / ch).astype(int); u = x / cw + .5 * (r % 2); c = np.floor(u).astype(int) % nx
    fx, fy = (u % 1) * cw, (y / ch % 1) * ch
    d = np.minimum(np.minimum(fx, cw - fx), np.minimum(fy, ch - fy))
    t = rnd(nx * ny, seed)[(r * nx + c)]
    col = lerp(tones[0], tones[1], np.clip(t * .8 + (noise(h, w, seed + 1, 150) - .5) * 1.1 + .1, 0, 1))
    col = lerp(full(h, w, mortar), col, step(.2, 1.1, d))
    return shade(col, .88 + .2 * noise(h, w, seed + 2, 60, (.5, 1), 1.5)), np.full((h, w), .9)
def scatter(h, w, seed, size, flat=1.0):                                # rough stones: nearest and second nearest of scattered points, repeating
    r = np.random.default_rng(seed); ny, nx = max(1, round(h / (size * flat))), round(w / size)
    y, x = grid(h, w); gy, gx = h / ny, w / nx
    px, py = r.random((ny, nx)) * .8 + .1, r.random((ny, nx)) * .7 + .15
    cy, cx = np.floor(y / gy).astype(int), np.floor(x / gx).astype(int)
    d1 = np.full((h, w), 1e9); d2 = d1.copy(); who = np.zeros((h, w), int)
    for j in (-1, 0, 1):
        for i in (-1, 0, 1):
            a, b = cy + j, cx + i; aa, bb = a % ny, b % nx
            d = np.hypot((x - (b + px[aa, bb]) * gx), (y - (a + py[aa, bb]) * gy) / flat)
            near = d < d1
            d2 = np.where(near, d1, np.minimum(d2, d)); who = np.where(near, aa * nx + bb, who); d1 = np.where(near, d, d1)
    return d2 - d1, who
def rubble(h, w, seed=60, tones=((.42, .40, .36), (.66, .62, .54)), size=.34, flat=.62, joint=(.55, .52, .45)):
    e, who = scatter(h, w, seed, size * PPM, flat)
    t = rnd(who.max() + 1, seed + 1)[who]
    col = lerp(tones[0], tones[1], np.clip(t + (noise(h, w, seed + 2, 12) - .5) * .7, 0, 1))
    return lerp(full(h, w, joint) * .82, shade(col, .82 + .22 * step(1, 8, e)), step(.8, 3.2, e)), np.full((h, w), .92)
def ashlar(h, w, seed=70, tones=((.55, .52, .45), (.70, .66, .57)), ch=.33, cw=.75):
    y, x = grid(h, w); ny, nx = round(h / (ch * PPM)), round(w / (cw * PPM)); a, b = h / ny, w / nx
    r = np.floor(y / a).astype(int); u = x / b + .5 * (r % 2) + .2 * rnd(ny, seed)[r]; c = np.floor(u).astype(int) % nx
    d = np.minimum(np.minimum(u % 1, 1 - u % 1) * b, np.minimum(y / a % 1, 1 - y / a % 1) * a)
    col = lerp(tones[0], tones[1], np.clip(rnd(nx * ny, seed + 1)[r * nx + c] * .7 + (noise(h, w, seed + 2, 90, (.4, 1), 1.5) - .5) + .15, 0, 1))
    return shade(col, .70 + .3 * step(.3, 2, d)), np.full((h, w), .9)
def tiles(h, w, seed=80, kind='plain', tones=((.35, .20, .155), (.565, .345, .26)), moss=.24):
    y, x = grid(h, w)
    th, tw = {'plain': (.155, .18), 'pan': (.33, .235), 'slate': (.17, .24), 'shingle': (.20, .10)}[kind]
    ny, nx = round(h / (th * PPM)), round(w / (tw * PPM)); a, b = h / ny, w / nx
    r = np.floor(y / a).astype(int); f = y / a % 1; off = 0 if kind == 'pan' else .5 * (r % 2)
    u = x / b + off; c = np.floor(u).astype(int) % nx; g = u % 1
    t = rnd(nx * ny, seed)[r * nx + c]
    col = lerp(tones[0], tones[1], np.clip(t * .75 + (noise(h, w, seed + 1, h * .8, (1, 1), 2.4) - .5) * .55 + .2, 0, 1))
    if kind == 'pan': s = .74 + .34 * np.sin(np.pi * np.clip(g * 1.25, 0, 1)) - .22 * step(.8, .98, g)      # the S of a pantile
    else: s = 1 - .40 * np.exp(-(np.minimum(g, 1 - g) * b / 1.1) ** 2)
    lip = .05 * PPM if kind != 'pan' else .06 * PPM
    s = s * (1 - .42 * np.exp(-((1 - f) * a / (lip * .55)) ** 2)) * (1.05 - .1 * f)                       # shadow under the course above
    grime = step(.60, .82, noise(h, w, seed + 2, 90, (.6, 1), 1.1)) * moss
    return lerp(shade(col, s), shade(full(h, w, (.27, .265, .20)), s), grime), np.full((h, w), .85 if kind != 'slate' else .6)
def sheet(h, w, seed=90, col=(.40, .41, .41), rust=.5, seam=.62):                                         # painted or galvanised iron, standing seams
    y, x = grid(h, w); n = round(w / (seam * PPM)); b = w / n; g = np.minimum(x / b % 1, 1 - x / b % 1) * b
    c = shade(full(h, w, col), .86 + .25 * noise(h, w, seed, 180, (.3, 1), 2))
    c = lerp(c, full(h, w, (.40, .25, .17)), step(.60, .8, noise(h, w, seed + 1, 80, (.3, 1), 1.3)) * rust)
    return shade(c, 1 - .35 * np.exp(-((g - 2) / 1.2) ** 2) + .12 * np.exp(-(g / 1.5) ** 2)), np.full((h, w), .6)
def felt(h, w, seed=95):                                                # tarred roofing felt, laid in rolls a metre wide
    y, x = grid(h, w); n = round(h / (1.0 * PPM)); b = h / n; g = np.minimum(y / b % 1, 1 - y / b % 1) * b
    c = lerp((.215, .213, .21), (.345, .34, .325), np.clip(.5 + (noise(h, w, seed, 34, (1, 1), 1.2) - .5) * .9 + (noise(h, w, seed + 1, 5, (1, 1), .8) - .5) * .5, 0, 1)); r = np.random.default_rng(seed + 2)      # nothing wide in it: whatever is wide shows as a band down the whole roof
    c = shade(c, 1 - .10 * step(.55, .75, noise(h, w, seed + 3, 30, (.12, 1), 1.3)))                            # tar that ran down
    X = np.cumsum(r.uniform(3.5, 7.5, 40)) * PPM
    for q in X[X < w - 4 * PPM]: c = shade(c, 1 - .34 * np.exp(-((x - q) / 1.8) ** 2) + .07 * ((x > q) & (x < q + .10 * PPM)))        # where one roll ends and the next begins
    for q in range(max(2, round(w / PPM / 8))):                                                             # patches, newer and blacker, or gone grey
        a, b, u, v = r.uniform(.1, w / PPM - 1.2) * PPM, r.uniform(.05, .45) * h, r.uniform(.35, .95) * PPM, r.uniform(.3, .5) * h; e = np.minimum(np.minimum(x - a, a + u - x), np.minimum(y - b, b + v - y)); c = shade(c, 1 + (r.uniform(.12, .22) if q % 3 == 0 else -r.uniform(.14, .30)) * step(-1, 1, e) - .22 * np.exp(-(e / 1.5) ** 2))
    return shade(c, 1 - .38 * np.exp(-((g - 1) / 1.6) ** 2)), np.full((h, w), .93)
def dirt(h, w, seed=97): return lerp((.33, .285, .22), (.50, .445, .35), noise(h, w, seed, 30, (1, 1), .9) * .6 + noise(h, w, seed + 1, 8, (1, 1), .8) * .4), np.full((h, w), .97)

PAN = ((.37, .215, .165), (.585, .37, .28))
FIELD = ('fieldstone', 1.0, lambda h, w: rubble(h, w, 66, ((.40, .37, .34), (.68, .62, .56)), .30, .85))
def wattle(h, w, seed=98):                                              # willow rods woven round stakes
    y, x = grid(h, w); s = w / round(w / (.33 * PPM)); r = h / round(h / (.042 * PPM)); i = np.floor(y / r).astype(int); k = np.floor(x / s).astype(int); over = .5 + .5 * np.cos(np.pi * (x / s + i))
    c = lerp((.25, .20, .15), (.47, .39, .29), np.clip(over * .7 + (noise(h, w, seed, 9, (.4, .1), 1) - .5) * 1.1, 0, 1)); f = y / r % 1
    return shade(c, (.55 + .6 * np.sqrt(np.clip(1 - (2 * f - 1) ** 2, 0, 1))) * (.75 + .3 * over)), np.full((h, w), .9)
def ends(h, w, seed=99):                                                # split firewood, stacked: sawn ends
    e, who = scatter(h, w, seed, .15 * PPM, .85); t = rnd(who.max() + 1, seed + 1)[who]
    return shade(lerp((.40, .32, .235), (.68, .57, .42), np.clip(t + (noise(h, w, seed, 5) - .5) * .6, 0, 1)), .28 + .76 * step(.3, 2.6, e)), np.full((h, w), .9)
def timbered(h, w, seed=101):                                           # one storey of timber frame with limed panels between
    c, _ = plaster(h, w, 41, (.80, .77, .69), .35); c = c.copy(); y, x = grid(h, w); m = np.zeros((h, w)); n = round(w / (1.10 * PPM)); s = w / n; t = .095 * PPM; r = rnd(n, seed)
    m = np.maximum(m, np.abs((x / s + .5) % 1 - .5) * s < t)            # posts
    for z, k in ((0, 1.3), (h, 1.3), (h * .50, .8)): m = np.maximum(m, np.abs(y - z) < t * k)
    for i in range(n):                                                  # braces, some one way, some the other
        if r[i] < .42: d = 1 if r[i] < .21 else -1; u = (x - i * s) / s; u = u if d > 0 else 1 - u; m = np.maximum(m, (np.abs(u - y / (h * .5)) * s * .75 < t) & (y < h * .5) & (u > 0) & (u < 1))
    g = noise(h, w, seed + 1, 8, (.3, .3), 1); wood_ = lerp((.20, .155, .12), (.36, .29, .23), g); e = (m - np.roll(m, 1, 0) != 0) | (m - np.roll(m, 1, 1) != 0)
    return shade(np.where(m[..., None] > 0, wood_, c), 1 - .35 * e), np.full((h, w), .9)
# by page: name, height in metres (of one repeat), painter
STRIPS = [[('thatch', 3.24, thatch), ('ridge', 0.72, ridge), ('logs', 1.62, logs), ('limed', 1.62, lambda h, w: logs(h, w, 24, .9)), ('boards', 1.8, boards),
           ('tarred', 1.2, lambda h, w: boards(h, w, 35, .18, (.155, .14, .125), (.29, .26, .235))), ('plaster', 1.6, plaster), FIELD,
           ('shingle', 1.2, lambda h, w: tiles(h, w, 86, 'shingle', ((.285, .265, .24), (.47, .445, .405)), .3)),
           ('pan', 1.98, lambda h, w: tiles(h, w, 82, 'pan', PAN)), ('brick', 1.54, brick), ('felt', 1.0, felt), ('dirt', 1.0, dirt), ('wattle', 0.84, wattle), ('ends', 0.7, ends),
           ('paint', 1.2, lambda h, w: boards(h, w, 131, .16, (.73, .725, .70), (.86, .85, .82)))],                    # painted white, or any other colour by its tint; tints above 1 are cut off
          [('plaster', 1.8, lambda h, w: plaster(h, w, 40, (.80, .785, .745), .28)), ('brick', 1.54, brick), ('rubble', 1.7, rubble), ('ashlar', 1.98, ashlar), FIELD, ('plain', 1.86, tiles), ('pan', 1.98, lambda h, w: tiles(h, w, 82, 'pan', PAN)),
           ('slate', 1.7, lambda h, w: tiles(h, w, 84, 'slate', ((.225, .24, .265), (.375, .39, .415)), .2)), ('sheet', 1.2, sheet), ('felt', 1.0, felt), ('boards', 1.2, boards), ('dirt', 0.5, dirt), ('timbered', 2.7, timbered)]]

# ---- cells: windows, doors, gates, painted at DPM texels a metre
def box(c, x0, y0, x1, y1, col, k=1.0):                                 # in metres; k: how much it covers
    a = c[max(0, round(y0 * DPM)):round(y1 * DPM), max(0, round(x0 * DPM)):round(x1 * DPM)]
    a[...] = a * (1 - k) + np.asarray(col) * k
def wood(h, w, col, seed, upright=True): return shade(full(h, w, col), .78 + .42 * noise(h, w, seed, 7, (.03, 1) if upright else (1, .03), 1.1))
def window(wm, hm, cols, rows, frame=(.78, .77, .72), case=None, seed=1, wings=2):
    h, w = round(hm * DPM), round(wm * DPM); c = wood(h, w, frame, seed).copy(); b = .075
    y, x = grid(h, w)
    g = lerp((.055, .065, .075), (.20, .23, .255), np.clip(y / h * .7 + (noise(h, w, seed + 1, 90) - .5) * .7, 0, 1))       # dark room, a little sky
    iw, ih, bar, mid = wm - 2 * b, hm - 2 * b, .028, .055
    for i in range(cols):
        for j in range(rows):
            l = b + iw * i / cols + (mid if wings == 2 and i * 2 == cols else bar) / 2; r = b + iw * (i + 1) / cols - (mid if wings == 2 and (i + 1) * 2 == cols else bar) / 2
            t0 = b + ih * j / rows + bar / 2; t1 = b + ih * (j + 1) / rows - bar / 2
            ys, xs = slice(round(t0 * DPM), round(t1 * DPM)), slice(round(l * DPM), round(r * DPM))
            c[ys, xs] = g[ys, xs]; c[round(t1 * DPM) - 4:round(t1 * DPM), xs] *= .6
    if case is not None:                                                # painted casing round it
        for q in ((0, 0, b * .8, hm), (wm - b * .8, 0, wm, hm), (0, 0, wm, b * .8), (0, hm - b, wm, hm)): box(c, *q, case, .85)
    c[:3] *= .5; return c
def planks(wm, hm, col, seed, wide=.18, braces=(), iron=True, two=False):
    h, w = round(hm * DPM), round(wm * DPM); c = wood(h, w, col, seed).copy(); x = np.arange(w) / DPM; n = max(2, round(wm / wide))
    t = .82 + .32 * rnd(n, seed + 2)[np.clip((x / wm * n).astype(int), 0, n - 1)]; d = np.abs(((x / wm * n + .5) % 1) - .5) * wm / n
    c *= (t * (1 - .55 * np.exp(-(d / .008) ** 2)))[None, :, None]
    for z in braces: box(c, .03, z - .07, wm - .03, z + .07, np.asarray(col) * .82, .8); box(c, .03, z - .085, wm - .03, z - .07, (.08, .07, .06), .6)
    if two: box(c, wm / 2 - .012, 0, wm / 2 + .012, hm, (.05, .045, .04))
    if iron: at = wm / 2 + .05 if two else wm * .82; box(c, at, hm * .47, at + .05, hm * .53, (.12, .11, .10))
    c[:, :3] *= .5; c[:, -3:] *= .5; c[-3:] *= .5; return c
def panel(wm, hm, col, seed, light=.35):                               # a panelled house door with a light above
    c = planks(wm, hm, col, seed, 9, (), True); z = hm - light - .06; q = np.asarray(col)
    for y0, y1 in ((.15, z * .42), (z * .48, z - .1)): box(c, .12, y0, wm - .12, y1, q * .72, .8); box(c, .15, y0 + .03, wm - .15, y1 - .03, q * 1.08, .8)
    if light:
        box(c, .07, hm - light, wm - .07, hm - .06, (.10, .115, .13))
        for x in (wm / 3, wm * 2 / 3): box(c, x - .012, hm - light, x + .012, hm - .06, col)
    return c
def logend(wm, hm):                                                    # sawn ends of a corner's logs, one above the other
    h, w = round(hm * DPM), round(wm * DPM); y, x = grid(h, w); f = (y / (.27 * DPM)) % 1 - .5
    r = np.hypot((x / w - .5) * 2, f * 2.1); ring = .5 + .5 * np.sin(r * 26)
    return shade(lerp((.40, .335, .255), (.56, .485, .385), np.clip(ring * .5 + noise(h, w, 5, 20) * .6, 0, 1)), 1 - .75 * step(.86, 1.05, r))
def flat(wm, hm, v): return np.full((round(hm * DPM), round(wm * DPM), 3), float(v))
WHITE, BLUE, GREEN, BROWN, GREY = (.80, .79, .74), (.33, .45, .56), (.28, .37, .29), (.36, .25, .175), (.45, .42, .37)
CELLS = [('window6', .95, 1.15, lambda a, b: window(a, b, 2, 3, WHITE, None, 1)), ('window6b', .95, 1.15, lambda a, b: window(a, b, 2, 3, WHITE, BLUE, 2)),
         ('window6g', .95, 1.15, lambda a, b: window(a, b, 2, 3, (.70, .67, .6), GREEN, 3)), ('window4', .7, .8, lambda a, b: window(a, b, 2, 2, (.62, .58, .5), None, 4)),
         ('hatch', .5, .5, lambda a, b: planks(a, b, (.25, .22, .19), 5)), ('stable', .8, .45, lambda a, b: window(a, b, 4, 1, (.45, .42, .37), None, 6, 1)),
         ('sash', 1.0, 1.7, lambda a, b: window(a, b, 2, 4, WHITE, None, 7, 1)), ('tall', 1.05, 1.85, lambda a, b: window(a, b, 2, 4, (.74, .72, .66), None, 8)),
         ('tallb', 1.05, 1.85, lambda a, b: window(a, b, 2, 3, (.40, .31, .23), None, 9)), ('pointed', 1.2, 2.88, lambda a, b: window(a, b, 4, 8, (.30, .29, .27), None, 10, 1)),
         ('shutter', .48, 1.15, lambda a, b: planks(a, b, GREEN, 11, .12, (.2, .95), False)), ('shutterw', .52, 1.7, lambda a, b: planks(a, b, (.62, .64, .62), 12, .13, (.25, 1.45), False)),
         ('door', 1.0, 2.0, lambda a, b: planks(a, b, BROWN, 13, .16, (.35, 1.6))), ('doorp', 1.0, 2.25, lambda a, b: panel(a, b, (.40, .30, .21), 14)),
         ('doorg', 1.0, 2.25, lambda a, b: panel(a, b, GREEN, 15)), ('gate', 3.4, 2.8, lambda a, b: planks(a, b, GREY, 16, .2, (.4, 1.4, 2.4), True, True)),
         ('gated', 3.4, 2.8, lambda a, b: planks(a, b, (.27, .235, .2), 17, .2, (.4, 1.4, 2.4), True, True)), ('halfdoor', 1.2, 1.9, lambda a, b: planks(a, b, GREY, 18, .2, (.3, .85, 1.15, 1.7))),
         ('logend', .27, 2.7, logend), ('shop', 2.6, 2.6, lambda a, b: window(a, b, 3, 2, (.30, .22, .16), None, 19, 1)), ('dark', .3, .3, lambda a, b: flat(a, b, .05)),
         ('white', .3, .3, lambda a, b: flat(a, b, 1)), ('arch', 1.1, 2.6, lambda a, b: window(a, b, 2, 6, (.45, .43, .38), None, 21, 1))]
GLASS = {n for n, *_ in CELLS if n.startswith('window') or n in ('sash', 'tall', 'tallb', 'shop', 'arch', 'pointed', 'stable')}
PAGE_CELLS = ['window6 window6b window6g window4 hatch stable shutter door doorp gate gated halfdoor logend dark white'.split(),
              'window6 window4 hatch stable sash tall tallb pointed shutter shutterw door doorp doorg halfdoor gate gated shop dark white arch'.split()]

def layout(page):
    """Strips: name -> (first row of the repeat, rows); cells: name -> (x, y, w, h) in texels. Rows count from the bottom."""
    s, c, y = {}, {}, 0
    for n, m, _ in STRIPS[page]: k = round(m * PPM); s[n] = (y + PAD, k); y += k + 2 * PAD
    x = row = 0
    for n, w, h, _ in sorted((q for q in CELLS if q[0] in PAGE_CELLS[page]), key=lambda q: -q[2]):
        a, b = round(w * DPM), round(h * DPM)
        if x + a + 8 > W: x, y, row = 0, y + row, 0
        c[n] = (x + 4, y + 4, a, b); x += a + 8; row = max(row, b + 8)
    if y + row > H: raise SystemExit(f'page {page} is too small: {y + row} rows')
    return s, c
_mean = {}
def mean(name, page):
    """The average colour of a material, sRGB: what the coarsest level of detail wears."""
    if (name, page) not in _mean: _mean[name, page] = next(f(round(m * PPM), W)[0] for n, m, f in STRIPS[page] if n == name).reshape(-1, 3).mean(0)
    return _mean[name, page]
def png(path, a):                                                      # a: (h, w, 3 or 4) bytes, row 0 at the bottom
    h, w, n = a.shape; raw = np.concatenate([np.zeros((h, 1), np.uint8), a[::-1].reshape(h, w * n)], 1).tobytes()
    def part(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + part(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, {3: 2, 4: 6}[n], 0, 0, 0)) + part(b'IDAT', zlib.compress(raw, 6)) + part(b'IEND', b''))
def paint(folder):
    """build_base.png and build_surface.png (red roughness, green metal, blue baked shadow, alpha mask): page 0 is the lower half, page 1 the upper."""
    C, S = [], []
    for page in (0, 1):
        s, c = layout(page); col = np.full((H, W, 3), .4); srf = np.zeros((H, W, 4)); srf[:] = .9, 0, 1, 1
        for n, m, f in STRIPS[page]:
            y, k = s[n]; a, r = f(k, W); rows = np.arange(-PAD, k + PAD) % k
            col[y - PAD:y + k + PAD] = a[rows]; srf[y - PAD:y + k + PAD, :, 0] = r[rows]
        for n, w, h, f in CELLS:
            if n not in c: continue
            x, y, a, b = c[n]; q = np.pad(f(w, h)[:b, :a], ((4, 4), (4, 4), (0, 0)), 'edge'); at = slice(y - 4, y + b + 4), slice(x - 4, x + a + 4)
            col[at] = q; srf[at + (0,)] = np.where((q.mean(-1) < .26) & (n in GLASS), .15, .85)
        C.append(col); S.append(srf)
    for n, q in (('base', C), ('surface', S)): png(f'{folder}/build_{n}.png', (np.clip(np.concatenate(q), 0, 1) * 255 + .5).astype(np.uint8))
if __name__ == '__main__': paint(os.getcwd() + '/out/assets/build'); print('two pages painted'); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import kit; kit.start(); kit.export_atlas('build')
