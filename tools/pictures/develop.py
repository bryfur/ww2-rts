#!/usr/bin/env python3
"""Develop a picture taken in the game as a press photograph of 1939: develop.py IN.png OUT.jpg [key=value ...]
crop=X,Y,W (parts of the picture's width and height; 3:2 is kept), turn=DEGREES, light=1.0 (exposure), hard=1.0 (contrast), blue=0.4 (how much the film sees blue), soft=0.6 (lens, points),
haze=0 (0..1, more towards the top), scratch=1 (dust and hairs), dark=0.35 (corners), clear=0 (0..1, more between light and dark within a hand's breadth), grit=0 (stones and dust on ground that is too smooth so near), hor=0.45 (where that ground begins, from
the top), smoke=X,Y,SIZE,DARK[;...] (a column of smoke from there, leaning to the right; SIZE of the picture's height, DARK 0..1). Grain is not in the file: shaders/text.frag lays it over what is shown, which keeps the files small."""
import sys, zlib
import numpy as np
from PIL import Image
from scipy import ndimage as nd
W, H = 1152, 768                                                       # Text::kPhotoWide, kPhotoHigh
src, out = sys.argv[1:3]
o = dict(crop="0,0,1", turn="0", light="1", hard="1", blue="0.4", soft="0.6", haze="0", scratch="1", dark="0.35", grit="0", clear="0", hor="0.45", smoke="")
for a in sys.argv[3:]:
    k, v = a.split("=", 1)
    if k not in o: sys.exit(f"what is {k}?")
    o[k] = v
f = {k: float(v) for k, v in o.items() if k not in ("crop", "smoke")}
im = Image.open(src).convert("RGB")
if f["turn"]: im = im.rotate(f["turn"], Image.BICUBIC, center=(im.width / 2, im.height / 2))
x, y, w = (float(v) for v in o["crop"].split(","))
if f["turn"]:                                                          # inside the turned picture
    m = abs(np.sin(np.radians(f["turn"]))) * 0.75
    x, y, w = x + m * w / 2, y + m * w / 2, w * (1 - m)
x0, y0, cw = x * im.width, y * im.height, w * im.width
ch = cw * H / W
if y0 + ch > im.height: y0 = max(0, im.height - ch)
im = im.resize((W, H), Image.LANCZOS, box=(x0, y0, x0 + cw, min(im.height, y0 + ch)))
a = np.asarray(im, np.float32) / 255
lin = a ** 2.2
b = f["blue"]
v = lin @ np.array([0.45 * (1 - b), 0.55 * (1 - b), b], np.float32)
rng = np.random.default_rng(zlib.crc32(out.split("/")[-1].encode()))
yy, xx = np.mgrid[0:H, 0:W]
def field(size, seed_shape=(256, 256)): return nd.gaussian_filter(rng.random(seed_shape).astype(np.float32), size, mode="wrap")
def even(a): return (a - a.mean()) / (a.std() + 1e-6)
if f["grit"]:                                                          # noise laid out on the ground, so that it runs together towards the horizon; only where the picture has nothing of its own
    h0 = f["hor"] * H; t = np.clip(yy - h0, 1, None) / H; z = 0.35 / t; X = (xx / W - 0.5) * z * 1.5
    g = 0
    for k, (scale, amount) in enumerate(((38, 0.5), (95, 0.8), (230, 0.7))):
        n = even(field(0.8, (512, 512)))
        fade = np.clip(1.6 - z * scale / 150, 0, 1)                    # finer than the film can hold
        g = g + amount * fade * nd.map_coordinates(n, [(z * scale * 2.2) % 512, (X * scale) % 512], order=1, mode="wrap")
    lv = np.log(np.maximum(v, 1e-4)); d = lv - nd.gaussian_filter(lv, 3)
    calm = np.exp(-(nd.gaussian_filter(d * d, 5) ** 0.5 / 0.055) ** 2)
    v = v * np.exp(f["grit"] * 0.34 * g * calm * np.clip((yy - h0) / 40, 0, 1))
def fbm(px, py, octaves=5):
    out, a = 0, 1
    for k in range(octaves): out = out + a * nd.map_coordinates(smokes[k], [py * 2 ** k % 256, px * 2 ** k % 256], order=1, mode="wrap"); a *= 0.55
    return out
if o["smoke"]:
    smokes = [even(field(1.3)) for _ in range(5)]
    for one in o["smoke"].split(";"):
        sx, sy, size, dark = (float(q) for q in one.split(","))
        up = (sy * H - yy) / (size * H)                                # 0 at the fire, 1 where it thins out
        q = np.clip(up, 0, 1.6); lean = 0.55 * q ** 1.5 * size * H; wide = (0.07 + 0.42 * q ** 0.75) * size * H
        off = (xx - sx * W - lean) / wide
        a, b_ = xx / 55 / size + sx * 90, yy / 48 / size + q * 1.2
        warp = fbm(a * 0.5 + 40, b_ * 0.5, 3)
        dens = 1.45 - np.abs(off) * 1.25 + 0.30 * fbm(a + warp * 0.5, b_ + warp * 0.4) - 0.55 * q ** 1.8
        al = np.clip(dens * 1.7, 0, 1) * np.clip(up * 30, 0, 1); al = al * al * (3 - 2 * al) * 0.94
        lit = nd.gaussian_filter(np.clip(dens, 0, 1.4), 2); shade = np.clip(0.5 + 0.5 * off * -0.5 + 0.9 * (lit - np.roll(lit, (-5, 5), (0, 1))), 0.05, 1.1)
        ref = np.percentile(v, 90)
        v = v * (1 - al) + al * ref * ((1 - dark) * 0.75 + 0.12) * (0.45 + 0.75 * shade)
v = nd.gaussian_filter(v, max(0.05, f["soft"]))
v = v + 0.10 * nd.gaussian_filter(np.clip(v - np.percentile(v, 88), 0, None), 14)      # light that spreads in the film
r2 = ((xx / W - 0.5) ** 2 + ((yy / H - 0.5) * H / W) ** 2) * 4
if f["haze"]: v = v * (1 - f["haze"] * (1 - yy / H) ** 1.5) + f["haze"] * (1 - yy / H) ** 1.5 * np.percentile(v, 92)
v = v * f["light"] / max(1e-4, np.percentile(v, 96)) * 0.86
v = v * (1 - f["dark"] * np.clip(r2 - 0.15, 0, None))
def cloud(size): return nd.zoom(rng.random((H // size + 3, W // size + 3)).astype(np.float32), size, order=3)[:H, :W] - 0.5
v = v * (1 + 0.07 * cloud(180) + 0.03 * cloud(40))                     # unevenly developed
v = np.clip(v, 0, None)
v = v ** (1 / 2.2)
v = 1 - np.exp(-1.9 * v ** (1.25 * f["hard"]))                         # the film's toe and shoulder
lo, hi = np.percentile(v, 0.7), np.percentile(v, 99.6)
v = np.clip((v - lo) / (hi - lo), 0, 1.04)
if f["clear"]:
    v = np.clip(v + f["clear"] * (0.55 * (v - nd.gaussian_filter(v, 28)) + 0.45 * (v - nd.gaussian_filter(v, 6))), 0, 1.04)
    v = v * (1 - 0.35 * f["clear"] * (1 - v))
v = 0.03 + 0.93 * v
if f["scratch"]:
    d = Image.new("L", (W * 2, H * 2), 0)
    from PIL import ImageDraw
    D = ImageDraw.Draw(d)
    for _ in range(int(9 * f["scratch"])):                             # dust
        X, Y, R = rng.random() * W * 2, rng.random() * H * 2, 0.8 + rng.random() ** 3 * 2.4
        D.ellipse((X - R, Y - R, X + R, Y + R), fill=int(90 + 120 * rng.random()))
    for _ in range(int(rng.integers(0, 3) * f["scratch"])):            # a hair
        X, Y, A = rng.random() * W * 2, rng.random() * H * 2, rng.random() * 6.3
        P = [(X, Y)]
        for _k in range(18): A += rng.normal(0, 0.22); X += np.cos(A) * 5; Y += np.sin(A) * 5; P.append((X, Y))
        D.line(P, fill=95, width=1)
    if rng.random() < 0.5 * f["scratch"]: X = rng.random() * W * 2; D.line([(X, 0), (X + rng.normal(0, 6), H * 2)], fill=45, width=1)      # the camera's own
    s = np.asarray(d.resize((W, H), Image.BOX), np.float32) / 255
    v = v + (0.97 - v) * s * 0.8
Image.fromarray(np.uint8(np.clip(v, 0, 1) * 255 + 0.5), "L").save(out, quality=80, optimize=True, progressive=False)
