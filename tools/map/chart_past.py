#!/usr/bin/env python3
"""What tells the land of 1937 from today's on a further chart (chart.py): chart_past.py asia --src SRC --work W --out H STEP ...

SRC as fetch.py leaves it (history/, vectors/); W/../src: tileList30.txt, tileList90.txt, cover_grid.geojson. The steps, each into H:
  history     history/: a link to the built-up ground of 1975. (HILDA+, by which Europe's map goes back to 1939, was looked at and left: in China it has the woods of today, and Formosa it does not know)
  towns       towns39.tsv, villages.npy: how many people lived where; data/world/towns.tsv first, then Wikidata's figures of 1925 to 1950, else the usual share of today's
  reservoirs  res/: lakes that dams made after 1937, turned back into valleys (reservoirs.py)
  woods       past.tif: where today's woods and fields were not yet, or were, by the shares of data/world/past_asia.tsv
  shores      corrections.geojson: land that was still sea, from data/world/shores_asia.tsv"""
import argparse, collections, json, math, os, re, statistics, subprocess, sys, time, urllib.parse, urllib.request, zipfile
from concurrent.futures import ProcessPoolExecutor
import numpy as np
import build as B, chart, reservoirs
from osgeo import gdal, ogr
from pyproj import Transformer
from shapely import contains_xy

HERE = os.path.dirname(os.path.abspath(__file__)) + "/../../"
BOX = {"asia": (59, -11, 147, 61)}                             # west, south, east, north
# Lakes that were there before the dam its database row names.
KEPT = {"Hongze", "Khanka"}
# Where a reservoir without a year is an old village tank or pond more often than not.
OLD_PONDS = {"India": 5.0, "Sri Lanka": 1e9, "Japan": 1e9, "Pakistan": 3.0, "South Korea": 1.0, "Taiwan": 2.0, "Iran": 1e9}
# People then for each one today, where no figure is known. Ours, from the growth of towns in each country.
GUESS = dict(CN=0.09, TW=0.16, HK=0.15, MO=0.4, MN=0.1, KP=0.18, KR=0.11, JP=0.5, RU=0.25, KZ=0.15, KG=0.12, UZ=0.16, TJ=0.1, TM=0.12, AF=0.1, IN=0.13, PK=0.09, BD=0.07, LK=0.3, NP=0.12, BT=0.1, MM=0.2, TH=0.14, LA=0.1,
             KH=0.12, VN=0.12, MY=0.1, SG=0.15, BN=0.12, ID=0.13, PH=0.1, TL=0.1, PG=0.05, IR=0.1, PW=0.4, FM=0.3, GU=0.3, MP=0.3)
WIKIDATA = dict(CN=148, TW=865, KP=423, KR=884, JP=17, MN=711, IN=668, PK=843, BD=902, LK=854, MM=836, TH=869, LA=819, KH=424, VN=881, MY=833, SG=334, ID=252, PH=928, KZ=232, UZ=265, KG=813, TJ=863, TM=874, RU=159)


def history(a, box):
    d = a.out + "/history"
    os.makedirs(d, exist_ok=True)
    g = "GHS_BUILT_S_E1975_GLOBE_R2023A_54009_100_V1_0.tif"
    if not os.path.lexists(f"{d}/{g}"):
        os.symlink(f"{a.src}/history/{g}", f"{d}/{g}")


def people(a):
    """Wikidata's figures of 1925 to 1950 (CC0), country by country."""
    f = a.out + "/wikidata_people.tsv"
    if not os.path.exists(f):
        with open(f + ".part", "w") as o:
            for k, q in WIKIDATA.items():
                ask = (f"SELECT ?i ?n ?y ?c WHERE {{ ?i wdt:P17 wd:Q{q}; p:P1082 ?s. ?s pq:P585 ?d; ps:P1082 ?n. BIND(YEAR(?d) AS ?y) FILTER(?y >= 1925 && ?y <= 1950) ?i wdt:P625 ?c. }}")
                for turn in range(3):
                    try:
                        r = urllib.request.Request("https://query.wikidata.org/sparql", data=urllib.parse.urlencode({"query": ask}).encode(), headers={"User-Agent": "map-fetch/1", "Accept": "text/tab-separated-values"})
                        rows = [l for l in urllib.request.urlopen(r, timeout=75).read().decode().split("\n")[1:] if l.count("\t") == 3]
                        o.writelines(f"{k}\t{l}\n" for l in rows)
                        print("wikidata", k, len(rows), flush=True)
                        break
                    except Exception as e:
                        print("wikidata", k, str(e)[:100], flush=True)
                        time.sleep(15 * (turn + 1))
                time.sleep(2)
        os.replace(f + ".part", f)
    items = {}
    for l in open(f):
        c, i, n, y, pt = l.rstrip("\n").split("\t")
        m, n, y = re.search(r"Point\(([-\d.eE]+) ([-\d.eE]+)\)", pt), re.match(r"\"?\+?([\d.]+)", n), re.search(r"\d{4}", y)
        if m and n and y:
            y = int(y.group())
            away = abs(y - B.THEN) + (0 if y <= 1941 else 1.5)
            if i not in items or away < items[i][0]:
                items[i] = (away, float(m[1]), float(m[2]), float(n[1]), f"{i.strip('<>').rsplit('/', 1)[-1]} {y}")
    return items


def towns(a, box):
    cell = lambda lo, la: (math.floor(lo * 20), math.floor(la * 20))
    known = collections.defaultdict(list)
    for _, lo, la, n, w in people(a).values():
        known[cell(lo, la)].append((lo, la, n, w))
    all_, villages = [], []
    with zipfile.ZipFile(a.src + "/history/allCountries.zip") as z:
        for row in z.open("allCountries.txt"):
            c = row.split(b"\t")
            if c[6] != b"P" or c[7] in (b"PPLX", b"PPLH", b"PPLQ", b"PPLW", b"PPLCH"):
                continue
            la, lo = float(c[4]), float(c[5])
            if not (box[1] < la < box[3] and box[0] < lo < box[2]):
                continue
            n = int(c[14] or 0)
            if n >= 1000:
                all_.append([lo, la, n, c[8].decode(), c[1].decode()])
            else:
                villages.append((lo, la))
    rows = [l.rstrip("\n").split("\t") for l in open(HERE + "data/world/towns.tsv", encoding="utf-8") if l[0] != "#" and l.strip()]
    hand = [dict(zip(rows[0], r + [""] * 20)) for r in rows[1:]]
    hand = [(float(h["lon"]), float(h["lat"]), int(h["people_1936"] or 0), h["name"], h.get("now", "")) for h in hand]
    hand = [h for h in hand if box[0] < h[0] < box[2] and box[1] < h[1] < box[3] and h[2] > 0]
    all_.sort(key=lambda t: -t[2])
    used, ratios, out = set(), collections.defaultdict(list), []
    for lo, la, n, cc, name in all_:
        k = math.cos(math.radians(la))
        got = [h for h in hand if h not in used and math.hypot((h[0] - lo) * k, h[1] - la) < (0.12 if name in h[3:] else 0.05)]
        if got:
            h = min(got, key=lambda h: (name not in h[3:], math.hypot((h[0] - lo) * k, h[1] - la)))
            used.add(h)
            out.append([h[0], h[1], h[2], n, name, cc, "table"])
            continue
        best, reach, of = None, 0.03, ""
        x, y = cell(lo, la)
        for i in (-1, 0, 1):
            for j in (-1, 0, 1):
                for u, v, m, w in known.get((x + i, y + j), ()):
                    d = math.hypot((u - lo) * k, v - la)
                    if d < reach and n * 0.02 < m < n * 1.2:
                        best, reach, of = m, d, w
        if best:
            ratios[cc].append(best / n)
        out.append([lo, la, best, n, name, cc, of])
    mid = {k: statistics.median(v) for k, v in ratios.items() if len(v) >= 40}
    with open(a.out + "/towns39.tsv", "w") as f:
        f.write("lon\tlat\tpeople\tnow\tname\tcountry\tfrom\n")
        for h in hand:
            if h not in used:
                out.append([h[0], h[1], h[2], 0, h[3], "", "table"])
        near = collections.defaultdict(list)                   # a suburb of today lies in the great town's own circle: it was a village
        for t in out:
            if t[6] == "table" and t[2] >= 100000:
                near[round(t[0]), round(t[1])].append(t)
        for lo, la, m, n, name, cc, of in out:
            if m is None:
                g = GUESS.get(cc, 0.12)
                m = min(n * min(0.9, max(g * 0.6, min(mid.get(cc, g), g * 1.6))), 60000 if cc != "JP" else 1e9)             # whoever was greater stands in the table
                big = [t for i in (-1, 0, 1) for j in (-1, 0, 1) for t in near.get((round(lo) + i, round(la) + j), ()) if math.hypot((t[0] - lo) * math.cos(math.radians(la)), t[1] - la) < 0.25]
                m, of = (min(m, 5000) if big else m), "ratio"
            f.write(f"{lo}\t{la}\t{round(m)}\t{n}\t{name}\t{cc}\t{of}\n")
    np.save(a.out + "/villages.npy", np.array(villages, np.float32))
    print(f"{len(out)} towns, {len(used)} of {len(hand)} rows of our table met a town of GeoNames, {sum(len(v) for v in ratios.values())} from Wikidata, {len(villages)} smaller places; shares", {k: round(v, 2) for k, v in mid.items()})


def drain(job):
    a, name, folder, q = job
    chart.FOLDER = folder
    chart.use(name)
    reservoirs.FWD = Transformer.from_crs(4326, B.PROJ, always_xy=True)
    try:
        r = reservoirs.drain((argparse.Namespace(src="", out=a.out + "/res"), q))
    except Exception as e:
        return dict(id=q["id"], failed=str(e)[:200])
    return r or dict(id=q["id"], none=True)


def lakes(a, box):
    d = a.out + "/res"
    os.makedirs(d, exist_ok=True)
    fine = [g.buffer(0.7) for _, g in chart.rings(a.chart)]
    v = ogr.Open(f"/vsizip/{a.src}/history/gdw.zip/GDW_v1_0_shp/GDW_reservoirs_v1_0.shp")
    lay = v.GetLayer()
    lay.SetSpatialFilterRect(*[box[i] for i in (0, 1, 2, 3)])
    todo = []
    for f in lay:
        year, before, area, dam, name, land = f["YEAR_DAM"] or -99, f["PRE_YEAR"] or -99, f["AREA_POLY"] or 0, f["DAM_NAME"] or "", f["RES_NAME"] or "", f["COUNTRY"]
        if f["LAKE_CTRL"] in ("Yes", "Maybe") or name in KEPT or 0 < before <= B.THEN or 0 < year <= B.THEN or (year <= 0 and area < OLD_PONDS.get(land, 0)):
            continue
        lon, lat = f["LONG_RIV"], f["LAT_RIV"]                  # (LONG_DAM is 0 in most of Asia's rows)
        near = any(contains_xy(g, lon, lat) for g in fine)
        if area < (0.6 if near else 4):
            continue
        todo.append(dict(id=f["GDW_ID"], name=name or dam or "?", dam=dam, year=year, country=land, area=area, height=f["DAM_HGT_M"], length=f["DAM_LEN_M"], lon=lon, lat=lat, least=32 if near else 128,
                         geom=bytes(f.GetGeometryRef().ExportToWkb())))
    todo.sort(key=lambda q: -q["area"])
    print(f"{len(todo)} reservoirs to drain, {sum(r['area'] for r in todo):.0f} km2; {sum(r['least'] == 32 for r in todo)} in the fine part", flush=True)
    log = d + "/done.jsonl"
    done = {}
    if os.path.exists(log):
        done = {r["id"]: r for r in map(json.loads, open(log)) if "failed" not in r}
    left, t0 = [q for q in todo if q["id"] not in done], time.time()
    with ProcessPoolExecutor(a.jobs) as ex, open(log, "a") as o:
        for i, r in enumerate(ex.map(drain, [(a, a.chart, chart.FOLDER, q) for q in left], chunksize=2)):
            o.write(json.dumps(r) + "\n")
            o.flush()
            done[r["id"]] = r
            if i % 100 == 99 or i == len(left) - 1:
                print(f"{i + 1}/{len(left)}, {time.time() - t0:.0f} s", flush=True)
    good = [r for r in done.values() if "box" in r]
    json.dump(good, open(d + "/list.json", "w"), indent=0)
    json.dump([], open(d + "/mines.json", "w"))
    print(f"{len(good)} drained, {sum(r['km2'] for r in good):.0f} km2; failed: {sum('failed' in r for r in done.values())}")


def today(job):
    """One tile of ESA WorldCover at 640 m: how many squares of each kind in each cell of 2 km."""
    name, folder, f = job
    chart.FOLDER = folder
    chart.use(name)
    for turn in range(5):
        try:
            d = gdal.Open(f)
            v = d.GetRasterBand(1).ReadAsArray(buf_xsize=562, buf_ysize=562)
            break
        except RuntimeError as e:
            time.sleep(5 * 2 ** turn)
    g = d.GetGeoTransform()
    lon, lat = np.meshgrid(g[0] + (np.arange(562) + 0.5) * g[1] * d.RasterXSize / 562, g[3] + (np.arange(562) + 0.5) * g[5] * d.RasterYSize / 562)
    x, y = Transformer.from_crs(4326, B.PROJ, always_xy=True).transform(lon, lat)
    i, j = np.floor((x - B.X0) / 2000).astype(int), np.floor((y - B.Y0) / 2000).astype(int)
    ok = (i >= 0) & (i < 4096) & (j >= 0) & (j < 4096) & (v > 0)
    return np.unique((j[ok] * 4096 + i[ok]) * 16 + B.CLASS[v[ok]], return_counts=True)


def woods(a, box):
    from rasterio import features
    from rasterio.transform import from_origin
    import fiona
    from scipy import ndimage as nd
    from shapely.geometry import Polygon, shape
    from shapely.ops import transform
    f = a.out + "/today.npy"
    if not os.path.exists(f):
        count = np.zeros((4096 * 4096, 10), np.uint16)
        files = chart.sources("", "cover", 3, (box[0] - 3, box[1], box[2] + 14, box[3]))
        t0 = time.time()
        with ProcessPoolExecutor(a.jobs) as ex:
            for k, (at, n) in enumerate(ex.map(today, [(a.chart, chart.FOLDER, q) for q in files])):
                count[at >> 4, at & 15] += n.astype(np.uint16)
                if k % 60 == 59:
                    print(f"{k + 1}/{len(files)} tiles, {time.time() - t0:.0f} s", flush=True)
        np.save(f, count.reshape(4096, 4096, 10))
    count = np.load(f)
    # Whose wood it is: the units of the table, on cells of 2 km.
    rows = [l.rstrip("\n").split("\t") for l in open(HERE + f"data/world/past_{a.chart}.tsv", encoding="utf-8") if l[0] != "#" and l.strip()][1:]
    fwd = Transformer.from_crs(4326, B.PROJ, always_xy=True)
    grid = np.zeros((4096, 4096), np.uint8)
    with fiona.open(f"zip://{a.src}/vectors/ne_10m_admin_1_states_provinces.zip") as z:
        units = [(q["properties"]["adm1_code"], shape(q["geometry"])) for q in z]
    kinds = {"crop": B.CROP, "grass": B.GRASS, "shrub": B.SHRUB, "wood": B.TREE, "marsh": B.WETLAND, "": B.GRASS}
    for i, r in enumerate(rows):
        if r[0].startswith("ring "):
            gs = [Polygon([tuple(map(float, p.split())) for p in r[0][5:].split(";")]).segmentize(0.2)]
        else:
            want = r[0].split(";")
            gs = [g for u, g in units if any(u == w or w[-1] == "*" and u.startswith(w[:-1]) for w in want)]
        gs = [transform(fwd.transform, g) for g in gs]
        m = features.rasterize([(g, 1) for g in gs], (4096, 4096), transform=from_origin(B.X0, B.Y0 + B.ROOT, 2000, 2000), all_touched=True)[::-1]
        grid[m > 0] = i + 1
    land = count.sum(-1).astype(np.float32) - count[..., B.WATER]
    out = np.zeros((6, 4096, 4096), np.float32)
    out[3:] = B.GRASS
    for i, r in enumerate(rows):
        m = grid == i + 1
        n = max(float(land[m].sum()), 1)
        now = {k: float(count[..., k][m].sum()) / n for k in (B.TREE, B.CROP, B.GRASS, B.SHRUB, B.WETLAND, B.BUILT)}
        wood, till = float(r[1] or 100 * now[B.TREE]) / 100, float(r[2] or 100 * now[B.CROP]) / 100
        wild = max(0, 1 - till / max(now[B.CROP], 1e-6))
        grown = now[B.TREE] + (wild * now[B.CROP] if r[5] == "wood" else 0)
        less = min(0.97, max(0, grown - wood) / max(now[B.TREE], 1e-6))
        more = min(0.95, max(0, wood - grown) / max(now[B.GRASS] + now[B.SHRUB], 1e-6))
        print(f"{r[-1].split(':')[0][:28]:28} wood {100 * now[B.TREE]:5.1f} -> {100 * wood:5.1f}, field {100 * now[B.CROP]:5.1f} -> {100 * till:5.1f}, built {100 * now[B.BUILT]:4.1f} | goes: of the wood {less:.2f}, of the fields {wild:.2f}; of the open land wood {more:.2f}")
        for k, v in enumerate((less, wild, more)):
            out[k][m] = v
        for k, v in zip((3, 4, 5), r[3:6]):
            out[k][m] = kinds[v]
    weight = nd.gaussian_filter((grid > 0).astype(np.float32), 5) + 1e-4
    for k in range(3):
        out[k] = np.where(grid > 0, nd.gaussian_filter(out[k], 5) / weight, 0) * 255
    ij = nd.distance_transform_edt(grid == 0, return_distances=False, return_indices=True)            # the shares end at the shore, the kinds go on
    near = nd.distance_transform_edt(grid == 0) < 5
    for k in range(6):
        out[k] = np.where(near, out[k][ij[0], ij[1]], out[k])
    d = gdal.GetDriverByName("GTiff").Create(a.out + "/past.tif", 4096, 4096, 6, gdal.GDT_Byte, ["COMPRESS=DEFLATE", "TILED=YES"])
    d.SetGeoTransform((B.X0, 2000, 0, B.Y0 + B.ROOT, 0, -2000))
    d.SetProjection(B.WKT)
    for k in range(6):
        d.GetRasterBand(k + 1).WriteArray(np.clip(out[k] + 0.5, 0, 255).astype(np.uint8)[::-1])
    d = None


def shores(a, box):
    rows = [l.rstrip("\n").split("\t") for l in open(HERE + f"data/world/shores_{a.chart}.tsv", encoding="utf-8") if l[0] != "#" and l.strip()]
    out = []
    for r in rows[1:]:
        ring = [[float(v) for v in p.split()] for p in r[1].split(";")]
        out.append({"type": "Feature", "properties": {"name": r[0]}, "geometry": {"type": "Polygon", "coordinates": [ring + ring[:1]]}})
    json.dump({"type": "FeatureCollection", "features": out}, open(a.out + "/corrections.geojson", "w"))
    print(len(out), "stretches of shore put back")


def main():
    p = argparse.ArgumentParser()
    p.add_argument("chart", choices=chart.CHARTS)
    p.add_argument("steps", nargs="+", choices=["history", "towns", "reservoirs", "woods", "shores"])
    for n in ("src", "work", "out"):
        p.add_argument("--" + n, required=True)
    p.add_argument("--jobs", type=int, default=4)
    a = p.parse_args()
    chart.use(a.chart)
    chart.FOLDER = a.work + "/../src"
    os.makedirs(a.out, exist_ok=True)
    for s in a.steps:
        {"history": history, "towns": towns, "reservoirs": lakes, "woods": woods, "shores": shores}[s](a, BOX[a.chart])


if __name__ == "__main__":
    main()
