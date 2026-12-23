#!/usr/bin/env python3
"""The railways of Morocco, Algeria and Tunisia about 1939, which OpenHistoricalMap does not have: rail_africa.py --src SRC --out MAPFOLDER

Writes rail-africa.lin beside europe.vec, in the form of rail-odbl.lin. Lines from Natural Earth 10m (public domain), drawn for a scale of 1:10 million: good to half a kilometre
or one. By general knowledge, not looked up: what is left out because it was built later, and what had a gauge of 1.00 or 1.055 m.
Libya's lines (Tripoli, Benghazi to Barce and Soluch) lie south of 34 degrees north, where the map has no land."""
import argparse, os, struct
from osgeo import ogr
from shapely import wkb
from vectors import RAIL, WINDOW, pack, to_map

LATER = {20647: "Taourirt to Nador, 2009", 20552: "Djebel Onk, phosphate line of the 1960s"}
NARROW = {20119, 20182, 20521, 20622, 20677, 20674, 20351, 20352, 20243, 20109, 20782, 20776, 20557, 20305, 20289, 20288}

if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--src", required=True)
    p.add_argument("--out", required=True)
    a = p.parse_args()
    ogr.UseExceptions()
    d = ogr.Open(f"/vsizip/{a.src}/vectors/ne_10m_railroads.zip/ne_10m_railroads.shp")
    l = d.GetLayer()
    l.SetSpatialFilterRect(-10, 33, 11.5, 37.4)
    out, km, narrow = [], 0.0, 0.0
    for f in l:
        g = f.GetGeometryRef()
        w, e, s, n = g.GetEnvelope()
        if f.GetFID() in LATER or n > 37.35 or (e < -1.0 and n > 35.95):       # Spain
            continue
        m = to_map(wkb.loads(bytes(g.ExportToWkb())).intersection(WINDOW))
        if m.is_empty:
            continue
        k = int(f.GetFID() in NARROW)
        out += pack(RAIL, k, m, 3)
        km, narrow = km + m.length / 1000, narrow + k * m.length / 1000
    with open(os.path.join(a.out, "rail-africa.lin"), "wb") as o:
        o.write(struct.pack("<8sI", b"WW2LIN1\0", len(out)))
        for kind, rank, q in out:
            o.write(struct.pack("<BBI", kind, min(rank, 255), len(q)) + q.tobytes())
    print(f"{len(out)} lines, {km:.0f} km, {narrow:.0f} of them narrow")
