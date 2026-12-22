#!/usr/bin/env python3
"""The motorways open on 1 September 1939, one line for both carriageways: motorways.py SRC OUT.txt
Each output line is "=Q lon lat lon lat ...", Q the quarter in which the stretch was opened, 1 for the first of 1933, 0 before; the end of the year where only that is known. From OpenHistoricalMap (CC0 unless tagged; other licences are left out)."""
import json, sys
from pyproj import CRS, Transformer
from shapely.geometry import LineString
from shapely.ops import linemerge, transform, unary_union
from shapely.strtree import STRtree
DATE = "1939-09-01"
M = Transformer.from_crs(4326, CRS.from_proj4("+proj=laea +lat_0=52 +lon_0=20 +datum=WGS84 +units=m"), always_xy=True)
alive = lambda t: t.get("start_date", "0000") <= DATE and (t.get("end_date", "9999") + "-99-99")[:10] >= DATE
def quarter(d):
    y, m = int(d[:4]), int(d[5:7]) if d[5:7].isdigit() else 12
    return max(0, (y - 1933) * 4 + (m - 1) // 3 + 1)
ways = {}
for e in json.load(open(sys.argv[1] + "/vectors/ohm_motorways.json"))["elements"]:
    t = e["tags"]
    if alive(t) and t.get("start_date") and t.get("license", "CC0").startswith("CC0"):
        p = [(q["lon"], q["lat"]) for q in e["geometry"] if q]
        if len(p) > 1:
            ways.setdefault(quarter(t["start_date"]), []).append(transform(M.transform, LineString(p)))
merged = []
for q in sorted(ways):
    m = unary_union(ways[q])
    m = m if m.geom_type == "LineString" else linemerge(m)
    merged += sorted(((q, g) for g in getattr(m, "geoms", [m])), key=lambda g: -g[1].length)
ways, when = [g for q, g in merged], []
kept, tree = [], None
total = sum(w.length for w in ways)
for (q, w) in merged:                              # the other carriageway runs within 60 m of one already kept
    if kept:
        near = [kept[i] for i in STRtree(kept).query(w.buffer(60))]
        w = w.difference(unary_union(near).buffer(60, cap_style="flat")) if near else w
    for g in getattr(w, "geoms", [w]):
        if g.length > 300:
            kept.append(g), when.append(q)
B = Transformer.from_crs(M.target_crs, 4326, always_xy=True)
with open(sys.argv[2], "w") as f:
    for q, g in zip(when, kept):
        f.write(f"={q} " + " ".join("%.6f %.6f" % B.transform(*p[:2]) for p in g.coords) + "\n")
print(f"{len(kept)} motorway lines, {sum(g.length for g in kept)/1000:.0f} km (of {total/1000:.0f} km of carriageway)")
