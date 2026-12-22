#!/usr/bin/env python3
"""A scanned book page of two columns as plain rows, one column after the other: columns.py BOOK.pdf OUT.col (needs pdftotext)."""
import re, subprocess, sys, html

t = subprocess.run(["pdftotext", "-bbox", sys.argv[1], "-"], capture_output=True, text=True, check=True).stdout
with open(sys.argv[2], "w", encoding="utf-8") as f:
    for n, page in enumerate(t.split("<page ")[1:], 1):
        w = float(re.search(r'width="([\d.]+)"', page)[1])
        words = [(*map(float, m[:4]), html.unescape(m[4])) for m in re.findall(r'<word xMin="([\d.]+)" yMin="([\d.]+)" xMax="([\d.]+)" yMax="([\d.]+)">(.*?)</word>', page)]
        if not words: continue
        # The gutter: where the fewest words stand, near the middle.
        cut = min((x / 2 for x in range(int(0.84 * w), int(1.16 * w))), key=lambda x: (sum(a < x < c for a, b, c, d, s in words), abs(x - w / 2)))
        for side in (0, 1):
            part = sorted((q for q in words if ((q[0] + q[2]) / 2 > cut) == bool(side)), key=lambda q: (q[1] + q[3]) / 2)
            rows = []
            for q in part:
                y = (q[1] + q[3]) / 2
                if rows and abs(y - rows[-1][0]) < 3.2: rows[-1][1].append(q); rows[-1][0] += (y - rows[-1][0]) / len(rows[-1][1])
                else: rows.append([y, [q]])
            for y, r in rows:
                r.sort()
                out, end = "", None
                for a, b, c, d, s in r:
                    out += "" if end is None else " " * max(1, int((a - end) / 4)); out += s; end = c
                f.write(out + "\n")
        f.write(f"#### page {n}\n")
