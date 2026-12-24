#!/usr/bin/env python3
"""The program's icon, drawn here: a sheet of the staff's map, a counter of infantry and an arrow of the red pencil.
   uv run --with pillow --with numpy tools/mac/icon.py     writes tools/mac/ww2.icns and tools/windows/ww2.ico; with a name after it also a PNG to look at."""
import math, os, sys
import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter
S = 2048                                        # drawn at twice the size
here = os.path.dirname(os.path.abspath(__file__))
dice = np.random.default_rng(1939)
def smooth(n, seed):                            # clouds of the paper and the land
    a = np.zeros((S, S))
    for k in (4, 8, 16, 32, 64):
        g = Image.fromarray((np.random.default_rng(seed + k).random((k + 1, k + 1)) * 255).astype(np.uint8)).resize((S, S), Image.BICUBIC)
        a += np.asarray(g) / 255 * (4 / k) ** n
    return (a - a.min()) / (a.max() - a.min())
paper = np.array([233, 223, 197.])[None, None] * (0.94 + 0.09 * smooth(0.7, 1))[..., None]
wood = smooth(0.9, 7)
green = np.clip((wood - 0.57) * 14, 0, 1)[..., None] * 0.62
paper = paper * (1 - green) + np.array([170, 184, 142.])[None, None] * green
im = Image.fromarray(np.clip(paper, 0, 255).astype(np.uint8)).convert("RGBA")
d = ImageDraw.Draw(im)
for k in range(1, 6): d.line([(S * k / 6 + 40, 0), (S * k / 6 - 40, S)], fill=(150, 138, 112, 255), width=4), d.line([(0, S * k / 6 - 40), (S, S * k / 6 + 40)], fill=(150, 138, 112, 255), width=4)
def curve(p, n=400):                            # through all points
    p = [p[0]] + p + [p[-1]]
    out = []
    for a, b, c, e in zip(p, p[1:], p[2:], p[3:]):
        for i in range(n):
            t = i / n
            out.append(tuple(0.5 * (2 * b[j] + (c[j] - a[j]) * t + (2 * a[j] - 5 * b[j] + 4 * c[j] - e[j]) * t * t + (3 * b[j] - a[j] - 3 * c[j] + e[j]) * t ** 3) for j in (0, 1)))
    return out
def stroke(p, colour, w, rough=0.0, on=None):
    l = Image.new("L", (S, S), 0)
    e = ImageDraw.Draw(l)
    for i, (x, y) in enumerate(p):
        r = w(i / len(p)) / 2 if callable(w) else w / 2
        e.ellipse([x - r, y - r, x + r, y + r], fill=255)
    if rough:
        grain = Image.fromarray((255 * np.clip(1 - rough * (dice.random((S // 5, S // 5)) > 0.62) * 0.35, 0, 1)).astype(np.uint8)).resize((S, S), Image.BILINEAR)
        l = ImageChops.multiply(l, grain)
    (on or im).paste(Image.new("RGBA", (S, S), colour), (0, 0), l)
stroke(curve([(1500, -40), (1390, 330), (1560, 700), (1330, 1080), (1500, 1500), (1350, 2100)]), (116, 154, 178, 255), lambda t: 46 + 26 * t)     # the river
def sheet(box, colour, edge, turn, lift):       # a counter that lies on the map
    w, h = box
    c = Image.new("RGBA", (w + 200, h + 200), 0)
    e = ImageDraw.Draw(c)
    e.rounded_rectangle([100, 100, 100 + w, 100 + h], 46, fill=edge)
    e.rounded_rectangle([116, 114, 100 + w - 16, 100 + h - 20], 36, fill=colour)
    return c
c = sheet((900, 640), (92, 109, 112, 255), (56, 67, 70, 255), 0, 0)
e = ImageDraw.Draw(c)
x0, y0, x1, y1 = 240, 285, 860, 645
ink = (240, 234, 216, 255)
e.line([(x0, y0), (x1, y1)], fill=ink, width=30), e.line([(x0, y1), (x1, y0)], fill=ink, width=30)
e.rectangle([x0 - 15, y0 - 15, x1 + 15, y1 + 15], outline=ink, width=36)
for k in (-1, 1):                               # two strokes over the box: a division has two crosses
    X, Y = 550 + k * 58, 212
    e.line([(X - 34, Y - 34), (X + 34, Y + 34)], fill=ink, width=20), e.line([(X - 34, Y + 34), (X + 34, Y - 34)], fill=ink, width=20)
c = c.resize((int(c.width * 1.22), int(c.height * 1.22)), Image.LANCZOS).rotate(5, Image.BICUBIC, expand=True)
shade = Image.new("RGBA", im.size, 0)
at = (130, 800)
shade.paste(Image.new("RGBA", c.size, (30, 24, 14, 170)), (at[0] + 22, at[1] + 46), c.split()[3])
im.alpha_composite(shade.filter(ImageFilter.GaussianBlur(34)))
im.alpha_composite(c, at)
red = (190, 38, 30, 255)
way = curve([(520, 760), (640, 480), (1000, 330), (1420, 500)])
stroke(way, red, lambda t: 92 - 16 * t, 0.9)
tip, back = (1640, 640), math.atan2(640 - 500, 1640 - 1390)
for s in (-1, 1):
    a = back + math.pi + s * 0.62
    stroke([(tip[0] + math.cos(a) * 420 * t / 200, tip[1] + math.sin(a) * 420 * t / 200) for t in range(201)], red, 80, 0.9)
stroke(curve([(1400, 512), (1530, 575), tip]), red, 76, 0.9)
# The shape Macs give their icons, with its shadow.
def rounded(size, r): m = Image.new("L", (S, S), 0); ImageDraw.Draw(m).rounded_rectangle([(S - size) / 2, (S - size) / 2, (S + size) / 2, (S + size) / 2], r, fill=255); return m
inner = im.resize((1648, 1648), Image.LANCZOS)
light = Image.fromarray(np.tile(np.linspace(1.05, 0.90, 1648)[:, None], (1, 1648)).astype(np.float32))
rgb = np.clip(np.asarray(inner)[..., :3] * np.asarray(light)[..., None], 0, 255).astype(np.uint8)
out = Image.new("RGBA", (S, S), 0)
m = rounded(1648, 370)
drop = Image.new("RGBA", (S, S), 0)
drop.paste((0, 0, 0, 110), (0, 20), m)
out.alpha_composite(drop.filter(ImageFilter.GaussianBlur(24)))
face = Image.new("RGBA", (S, S), 0)
face.paste(Image.fromarray(rgb).convert("RGBA"), (200, 200))
face.putalpha(m)
out.alpha_composite(face)
ImageDraw.Draw(out).rounded_rectangle([200, 200, S - 201, S - 201], 370, outline=(80, 68, 46, 130), width=6)
out = out.resize((1024, 1024), Image.LANCZOS)
out.save(os.path.join(here, "ww2.icns"), append_images=[out.resize((n, n), Image.LANCZOS) for n in (512, 256, 128, 64, 32)])
win = os.path.join(here, "..", "windows")
os.makedirs(win, exist_ok=True)
out.crop((90, 90, 934, 934)).resize((256, 256), Image.LANCZOS).save(os.path.join(win, "ww2.ico"), sizes=[(n, n) for n in (16, 24, 32, 48, 64, 128, 256)])
if len(sys.argv) > 1:
    v = Image.new("RGBA", (1500, 1060), (110, 130, 150, 255))
    v.alpha_composite(out, (10, 18))
    y = 40
    for n in (256, 128, 64, 32, 16): v.alpha_composite(out.resize((n, n), Image.LANCZOS), (1130, y)); y += n + 30
    v.convert("RGB").save(sys.argv[1])
