#!/usr/bin/env python3
# Joins pictures to one sheet: paste.py OUT.png WIDTH ROW [ROW...]; a row is "name=caption,name=caption", names from shots/look, sized to fill the width.
import sys
from PIL import Image, ImageDraw, ImageFont
out, W, rows = sys.argv[1], int(sys.argv[2]), sys.argv[3:]
try: font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 15)
except OSError: font = ImageFont.load_default(15)
made = []
for r in rows:
    q = [(*e.split('=', 1), '')[:2] for e in r.split(',')]; I = [(Image.open(f'shots/look/{n}.png').convert('RGB'), t or n) for n, t in q]
    h = int((W - 4 * (len(I) - 1)) / sum(i.width / i.height for i, _ in I)); s = Image.new('RGB', (W, h), (24, 24, 24)); x = 0
    for i, t in I:
        i = i.resize((round(i.width * h / i.height), h), Image.LANCZOS); d = ImageDraw.Draw(i); w = d.textlength(t, font); d.rectangle((0, 0, w + 10, 21), fill=(24, 24, 24)); d.text((5, 2), t, (235, 230, 215), font); s.paste(i, (x, 0)); x += i.width + 4
    made.append(s)
S = Image.new('RGB', (W, sum(m.height + 4 for m in made)), (24, 24, 24)); y = 0
for m in made: S.paste(m, (0, y)); y += m.height + 4
S.save(out); print(out, S.size)
