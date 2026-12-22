#!/usr/bin/env python3
"""Streets as they were in 1939, from old plans: tools/map/plans/*.txt -> data/map/streets_1939.tsv, which the game reads (src/map/streets.cpp).

    streets.py --lines DUMP [--check PICTURE --plan warsaw --image plan.jpg --box x0,y0,w,h --scale 1.2]

DUMP: what tools/map/lines prints of the towns' surroundings, without streets_1939.tsv ("-"). The new streets' ends are joined to it. With --check the
plan is drawn with the streets on it: red the new ones, blue today's that stay, thin and grey those that go.
A plan is set on the map by its control points (a thin plate, a little stiff). They were read off today's streets, which come from OpenStreetMap,
so the table falls under the ODbL like europe.net.
"""
import argparse, glob, os
import numpy as np
from pyproj import CRS, Transformer
from scipy.interpolate import RBFInterpolator
from shapely.geometry import LineString, Point, Polygon
from shapely.ops import unary_union, nearest_points

PROJ = CRS.from_proj4("+proj=laea +lat_0=52 +lon_0=20 +datum=WGS84 +units=m +no_defs")
BACK = Transformer.from_crs(PROJ, 4326, always_xy=True)
FORTH = Transformer.from_crs(4326, PROJ, always_xy=True)
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "../../data/map/streets_1939.tsv")
HEAD = """# Streets, roads and bridges of 1939 that today's map does not have, and those of today that were not there. Written by tools/map/streets.py from the
# files in tools/map/plans; src/map/streets.cpp lays it over europe.net when the map is read. ODbL, because it was fitted to OpenStreetMap's streets.
# kind: clear: today's roads inside go; gone: today's roads that run along this line go, up to `class`, `width` metres to either side; road, bridge: new.
# class, surface, town: as in src/map/net.hpp. points: lon lat, with semicolons.
# spans, deck (metres above the sea; 0 as the banks are) and kind (timber, else a truss) of bridges only; opened: year and month, empty: long there; railbridge: one that today's map has, but too short or too low; its rails are brought up to it.
kind	name	class	surface	width	town	points	source	spans	deck	kind	opened
"""

def pts(s): return [tuple(map(float, p.split(","))) for p in s.split()]

def read(path):
    at, rows, source, geo = [], [], "", False
    for l in open(path, encoding="utf-8"):
        if l.startswith("#"): continue
        q = l.rstrip("\n").split("\t")
        if q[0] == "at": at.append(pts(q[1])[0] + pts(q[2])[0])
        elif q[0] == "source": source = q[1]
        elif q[0] == "clear": rows.append(["clear", q[1], 0, 0, 0, 0, pts(q[2])])
        elif q[0] == "gone": rows.append(["gone", q[3], int(q[2]), 0, float(q[1]), 0, pts(q[4])])
        elif q[0] in ("road", "bridge", "railbridge"): rows.append([q[0], q[1], int(q[2]), int(q[3]), float(q[4]), int(q[5]), pts(q[6])] + q[7:11])
    P = np.array(at) if at else None
    if at: warp = lambda a: RBFInterpolator(P[:, :2], P[:, 2:], kernel="thin_plate_spline", smoothing=300)(np.array(a, float))
    else: warp = lambda a: np.array([FORTH.transform(*p) for p in a])          # a file without control points gives degrees
    for r in rows: r[6] = [tuple(p) for p in warp(r[6])]
    return P, rows, source

def runs_along(a, b, line, half):
    """Does the piece a-b run along `line` within `half` metres?"""
    m = Point((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
    if line.distance(m) > half: return False
    s = line.project(m); u, v = line.interpolate(max(0, s - 5)), line.interpolate(min(line.length, s + 5))
    c = abs((b[0] - a[0]) * (v.x - u.x) + (b[1] - a[1]) * (v.y - u.y)) / (np.hypot(b[0] - a[0], b[1] - a[1]) * np.hypot(v.x - u.x, v.y - u.y) + 1e-9)
    return c > 0.85

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--lines", required=True); ap.add_argument("--check"); ap.add_argument("--plan"); ap.add_argument("--image"); ap.add_argument("--box"); ap.add_argument("--scale", type=float, default=1.2)
    a = ap.parse_args()
    today = []
    for l in open(a.lines):
        q = l.split()
        if q[0] == "road" and int(q[1]) < 5: today.append((int(q[1]), LineString(np.array(q[5:], float).reshape(-1, 2))))
    if not today: raise SystemExit(f"{a.lines}: no roads in it")
    out, drawn = [], {}
    for path in sorted(glob.glob(os.path.join(HERE, "plans/*.txt"))):
        name = os.path.basename(path)[:-4]
        P, rows, source = read(path)
        area = unary_union([Polygon(r[6]).buffer(0) for r in rows if r[0] == "clear"])
        gone = [(r[2], r[4], LineString(r[6])) for r in rows if r[0] == "gone"]
        kept, lost = [], []
        for cls, l in today:
            for g in ([l.difference(area)] if not area.is_empty else [l]):
                for piece in getattr(g, "geoms", [g]):
                    c = list(piece.coords)
                    for u, v in zip(c, c[1:]):
                        (lost if any(cls <= k and runs_along(u, v, line, half) for k, half, line in gone) else kept).append(LineString([u, v]))
            if not area.is_empty and l.intersects(area): lost.append(l.intersection(area))
        near = unary_union(kept) if kept else None
        new = [r for r in rows if r[0] in ("road", "bridge")]
        lines = [LineString(r[6]) for r in new]
        loose = 0
        for i, r in enumerate(new):
            if r[0] == "bridge": continue
            for end in (0, -1):
                p = Point(r[6][end])
                near_by = [g for j, g in enumerate(lines) if j != i] + ([near] if near is not None else [])
                q = min((nearest_points(g, p)[0] for g in near_by), key=p.distance)
                d = p.distance(q)
                if d < 15: r[6][end] = (q.x, q.y)
                elif d < 45: r[6].insert(0 if end == 0 else len(r[6]), (q.x, q.y))
                else: loose += 1; print(f"{name}: an end of {r[1]} is loose, {d:.0f} m from the next street")
            lines[i] = LineString(r[6])
        print(f"{name}: {len(new)} streets, {sum(l.length for l in lines) / 1000:.1f} km; {sum(g.length for g in lost) / 1000:.1f} km of today's go; {loose} loose ends")
        for r in rows:
            q = [BACK.transform(*p) for p in r[6]]
            out.append("\t".join([r[0], r[1], str(r[2]), str(r[3]), f"{r[4]:g}", str(r[5]), ";".join(f"{x:.6f} {y:.6f}" for x, y in q), source] + r[7:11]))
        drawn[name] = (P, lines, kept, lost)
    open(OUT, "w", encoding="utf-8").write(HEAD + "\n".join(out) + "\n")
    if a.check:
        from PIL import Image, ImageDraw
        Image.MAX_IMAGE_PIXELS = None
        P, lines, kept, lost = drawn[a.plan]
        inv = RBFInterpolator(P[:, 2:], P[:, :2], kernel="thin_plate_spline", smoothing=300)
        x0, y0, w, h = map(float, a.box.split(",")); s = a.scale
        im = Image.open(a.image).convert("RGB").crop((int(x0), int(y0), int(x0 + w), int(y0 + h))).resize((int(w * s), int(h * s)), Image.LANCZOS)
        d = ImageDraw.Draw(im)
        for group, colour, wide in ((lost, (120, 120, 120), 1), (kept, (0, 80, 255), 2), (lines, (230, 0, 0), 3)):
            for g in group:
                for l in getattr(g, "geoms", [g]):
                    if l.geom_type != "LineString" or l.is_empty: continue
                    p = (inv(np.array(l.coords)) - [x0, y0]) * s
                    if p[:, 0].max() < 0 or p[:, 1].max() < 0 or p[:, 0].min() > w * s or p[:, 1].min() > h * s: continue
                    d.line([tuple(v) for v in p], fill=colour, width=wide)
        im.save(a.check)

main()
