#!/usr/bin/env python3
"""Ground that was still water in 1939: the IJsselmeer polders drained from 1942 on. (The Wieringermeer, 1930, stays.)
Writes SRC/corrections.geojson, which build.py burns in as water. Other post-1939 changes are listed in docs/map.md."""
import json, sys
from osgeo import ogr
from shapely import wkb
from shapely.geometry import mapping
src = sys.argv[1]
n = "ne_10m_admin_1_states_provinces"
ds = ogr.Open(f"/vsizip/{src}/vectors/{n}.zip/{n}.shp")          # keep it: the layer dies with it
lay = ds.GetLayer()
lay.SetAttributeFilter("name = 'Flevoland'")
fs = [{"type": "Feature", "properties": {"why": "drained 1942-1968"}, "geometry": mapping(wkb.loads(bytes(f.GetGeometryRef().ExportToWkb())))} for f in lay]
assert fs
json.dump({"type": "FeatureCollection", "features": fs}, open(src + "/corrections.geojson", "w"))
print("corrections:", len(fs))
