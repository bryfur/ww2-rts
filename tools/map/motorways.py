#!/usr/bin/env python3
"""The motorways open on 1 September 1939, one line for both carriageways: motorways.py SRC OUT.txt
Each output line is "lon lat lon lat ...". From OpenHistoricalMap (CC0 unless tagged; other licences are left out)."""
import json, sys
from pyproj import CRS, Transformer
from shapely.geometry import LineString
from shapely.ops import linemerge, transform, unary_union
from shapely.strtree import STRtree
DATE = "1939-09-01"
M = Transformer.from_crs(4326, CRS.from_proj4("+proj=laea +lat_0=52 +lon_0=20 +datum=WGS84 +units=m"), always_xy=True)
alive = lambda t: t.get("start_date", "0000") <= DATE and (t.get("end_date", "9999") + "-99-99")[:10] >= DATE
ways = []
for e in json.load(open(sys.argv[1] + "/vectors/ohm_motorways.json"))["elements"]:
    t = e["tags"]
    if alive(t) and t.get("start_date") and t.get("license", "CC0").startswith("CC0"):
        p = [(q["lon"], q["lat"]) for q in e["geometry"] if q]
        if len(p) > 1:
            ways.append(transform(M.transform, LineString(p)))
m = linemerge(unary_union(ways))
ways = sorted(getattr(m, "geoms", [m]), key=lambda g: -g.length)
kept, tree = [], None
total = sum(w.length for w in ways)
for w in ways:                              # the other carriageway runs within 60 m of one already kept
    if kept:
        near = [kept[i] for i in STRtree(kept).query(w.buffer(60))]
        w = w.difference(unary_union(near).buffer(60, cap_style="flat")) if near else w
    for g in getattr(w, "geoms", [w]):
        if g.length > 300:
            kept.append(g)
B = Transformer.from_crs(M.target_crs, 4326, always_xy=True)
with open(sys.argv[2], "w") as f:
    for g in kept:
        f.write(" ".join("%.6f %.6f" % B.transform(*p[:2]) for p in g.coords) + "\n")
print(f"{len(kept)} motorway lines, {sum(g.length for g in kept)/1000:.0f} km (of {total/1000:.0f} km of carriageway)")
