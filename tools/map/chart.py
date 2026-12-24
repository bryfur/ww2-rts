#!/usr/bin/env python3
"""A further chart of the world: heights and land cover on a plane of its own, block by block, the sources read from the net as each block needs them.

    chart.py asia --work W --list                          how many blocks, of which kind
    chart.py asia --work W --hist H --only 48,38,49,40     these blocks (columns and rows from the south-west), or --place 114,24,124,40 (west, south, east, north), or all
    chart.py asia --work W --out asia.map --assemble       every block that is finished, put together

build.py does the work; this names the plane, the sources and how fine each block is. A block is 128 km. Where a ring of data/world/chart_asia.tsv touches it, it is made with
heights every 64 m and cover every 32 m (Copernicus GLO-30 and ESA WorldCover, each read at half its fineness), elsewhere with 256 m and 128 m (GLO-90 at half, WorldCover at an eighth).
Nothing of the sources stays on the disk. A finished block is kept, so the work may be stopped and taken up at any time; 4 blocks at once take 4 threads and 5 GB.
H holds what chart_past.py makes: towns39.tsv, villages.npy, res/, corrections.geojson, history/."""
import argparse, json, math, os, subprocess, sys, time
from concurrent.futures import ProcessPoolExecutor, as_completed
import numpy as np
import build as B
from osgeo import gdal
from pyproj import CRS, Transformer
from shapely import contains_xy
from shapely.geometry import Polygon

HERE = os.path.dirname(os.path.abspath(__file__))
# The same rows as `charts` in src/map/world.cpp: latitude and longitude of the middle, and metres added to x so that all of it lies in the square.
CHARTS = {"asia": dict(lat=22, lon=112, east=640000, then=1937, west=60, south=-10.6, right=179, north=61)}
FINE, COARSE = 9, 7                                            # finest level of a block
BLOCKS, SIDE = 64, B.ROOT / 64
for k, v in {"GDAL_DISABLE_READDIR_ON_OPEN": "EMPTY_DIR", "GDAL_HTTP_USERAGENT": "map-fetch/1", "CPL_VSIL_CURL_ALLOWED_EXTENSIONS": ".tif", "GDAL_HTTP_MAX_RETRY": "6", "GDAL_HTTP_RETRY_DELAY": "3",
             "GDAL_HTTP_MULTIPLEX": "YES", "GDAL_HTTP_TIMEOUT": "120", "GDAL_HTTP_CONNECTTIMEOUT": "30", "VSI_CACHE": "TRUE", "VSI_CACHE_SIZE": "20000000", "CPL_VSIL_CURL_CACHE_SIZE": "64000000", "GDAL_INGESTED_BYTES_AT_OPEN": "65536"}.items():
    gdal.SetConfigOption(k, v)


def use(name):
    """Point build.py at this chart's plane."""
    c = CHARTS[name]
    B.PROJ = CRS.from_proj4(f"+proj=laea +lat_0={c['lat']} +lon_0={c['lon']} +x_0={c['east']} +datum=WGS84 +units=m +no_defs")
    B.WKT = B.PROJ.to_wkt()
    B.THEN, B.CLEARED = c["then"], ([0, 1], [35, 35])
    return c


HAVE = {}
FOLDER = None                                                  # where tileList30.txt, tileList90.txt and cover_grid.geojson are


def have(kind):
    if kind not in HAVE:
        if kind == "cover":
            HAVE[kind] = {f["properties"]["ll_tile"] for f in json.load(open(FOLDER + "/cover_grid.geojson"))["features"]}
        else:
            HAVE[kind] = set(open(f"{FOLDER}/tileList{kind[3:]}.txt").read().split())
    return HAVE[kind]


def sources(src, kind, step, box):
    """In place of build.sources: the files on the net that cover a box of degrees."""
    w, s, e, n = box
    out = []
    for la in range(math.floor(s / step) * step, math.ceil(n), step):
        for lo in range(math.floor(w / step) * step, math.ceil(e), step):
            ns, ew = f"{'N' if la >= 0 else 'S'}{abs(la):02d}", f"{'E' if lo >= 0 else 'W'}{abs(lo):03d}"
            if kind == "cover":
                if ns + ew in have(kind):
                    out.append(f"/vsicurl/https://esa-worldcover.s3.eu-central-1.amazonaws.com/v200/2021/map/ESA_WorldCover_10m_2021_v200_{ns}{ew}_Map.tif")
            else:
                res = kind[3:]
                t = f"Copernicus_DSM_COG_{ {'30': 10, '90': 30}[res] }_{ns}_00_{ew}_00_DEM"
                if t in have(kind):
                    out.append(f"/vsicurl/https://copernicus-dem-{res}m.s3.amazonaws.com/{t}/{t}.tif")
    return out


warp_ = B.warp


def warp(files, box, n, how, typ, nodata, overview="AUTO"):
    """build.warp with the overview named: GDAL would choose by each block's own window, and neighbours would differ. A failed read is tried again."""
    if files and "/vsicurl/" in files[0]:
        r = (box[2] - box[0]) / n
        overview = (0 if r < 50 else 1 if r < 90 else 2) if "worldcover" in files[0] else 0 if r > 40 and "30m" in files[0] or r > 160 else "NONE"
    for turn in range(5):
        try:
            return warp_(files, box, n, how, typ, nodata, overview)
        except RuntimeError as e:
            if turn == 4 or "/vsicurl/" not in (files or [""])[0]:
                raise
            print("again:", str(e)[:160], flush=True)
            gdal.VSICurlClearCache()
            time.sleep(5 * 3 ** turn)


B.sources, B.warp = sources, warp


def rings(name):
    rows = [l.rstrip("\n").split("\t") for l in open(f"{HERE}/../../data/world/chart_{name}.tsv", encoding="utf-8") if l[0] != "#" and l.strip()]
    return [(r[0], Polygon([tuple(map(float, p.split())) for p in r[1].split(";")])) for r in rows[1:]]


def blocks(name):
    """{(column, row): finest level} of every block with land of this chart."""
    c, out = CHARTS[name], {}
    fine = rings(name)
    back = Transformer.from_crs(B.PROJ, 4326, always_xy=True)
    t = np.linspace(0, 1, 9)
    for by in range(BLOCKS):
        for bx in range(BLOCKS):
            lon, lat = back.transform(*np.meshgrid(B.X0 + (bx + t) * SIDE, B.Y0 + (by + t) * SIDE))
            inside = (lon > c["west"]) & (lon < c["right"]) & (lat > c["south"]) & (lat < c["north"])
            if not inside.any() or not sources("", "dem90", 1, (lon[inside].min(), lat[inside].min(), lon[inside].max(), lat[inside].max())):
                continue
            out[bx, by] = FINE if any(contains_xy(g, lon, lat).any() for _, g in fine) else COARSE
    return out


def one(a, name, folder, b, leaf):
    global FOLDER
    FOLDER = folder
    use(name)
    os.nice(0)
    q = argparse.Namespace(**vars(a))
    q.leaf, q.dem = leaf, 30 if leaf == FINE else 90
    if leaf == FINE:
        have30 = have("dem90")
        HAVE["dem90"] = set()                                  # the finer source alone
        try:
            return B.block(q, *b)
        finally:
            HAVE["dem90"] = have30
    return B.block(q, *b)


def main():
    global FOLDER
    p = argparse.ArgumentParser()
    p.add_argument("chart", choices=CHARTS)
    p.add_argument("--work", required=True)
    p.add_argument("--hist", help="folder of chart_past.py; without it the land stays modern")
    p.add_argument("--jobs", type=int, default=4)
    p.add_argument("--zstd", type=int, default=12)
    p.add_argument("--only")
    p.add_argument("--place")
    p.add_argument("--fine", action="store_true", help="only the fine blocks")
    p.add_argument("--list", action="store_true")
    p.add_argument("--assemble", action="store_true")
    p.add_argument("--out")
    p.add_argument("--minutes", type=float, default=1e9, help="begin no block after so long")
    a = p.parse_args()
    a.src, a.beside, a.join, a.edge = a.hist or "", None, None, False
    c = use(a.chart)
    FOLDER = a.work + "/../src"
    os.makedirs(a.work, exist_ok=True)
    lib = a.work + "/kernels.so"
    if not os.path.exists(lib) or os.path.getmtime(lib) < os.path.getmtime(HERE + "/kernels.cpp"):
        subprocess.check_call(["g++", "-std=c++20", "-O3", "-march=native", "-shared", "-fPIC", "-o", lib, HERE + "/kernels.cpp", "-lzstd"])
    os.environ["WW2_KERNELS"] = lib
    todo = blocks(a.chart)
    fine = sum(v == FINE for v in todo.values())
    done = {b: json.load(open(f"{a.work}/{b[0]}_{b[1]}.done")) for b in todo if os.path.exists(f"{a.work}/{b[0]}_{b[1]}.done")}
    print(f"{len(todo)} blocks, {fine} of them fine; {len(done)} finished, {sum(d['bytes'] for d in done.values()) / 1e9:.2f} GB", flush=True)
    if a.list:
        for by in range(BLOCKS - 1, -1, -1):
            print("".join(" " if (bx, by) not in todo else ("#" if (bx, by) in done else "f") if todo[bx, by] == FINE else ("+" if (bx, by) in done else ".") for bx in range(BLOCKS)))
        return
    if a.assemble:
        tops = [b for b, d in done.items() if d["top"]]
        a.leaf = FINE
        B.top_levels(a, tops)
        B.assemble(a, ["top"] + [f"{x}_{y}" for x, y in sorted(tops, key=lambda b: (b[1], b[0]))])
        return
    want = [b for b in todo if b not in done and (not a.fine or todo[b] == FINE)]
    if a.only:
        x0, y0, x1, y1 = map(int, a.only.split(","))
        want = [b for b in want if x0 <= b[0] <= x1 and y0 <= b[1] <= y1]
    if a.place:
        w, s, e, n = map(float, a.place.split(","))
        back = Transformer.from_crs(B.PROJ, 4326, always_xy=True)
        mid = {b: back.transform(B.X0 + (b[0] + 0.5) * SIDE, B.Y0 + (b[1] + 0.5) * SIDE) for b in want}
        want = [b for b in want if w <= mid[b][0] <= e and s <= mid[b][1] <= n]
    want.sort(key=lambda b: (-todo[b], b[1], b[0]))
    t0, n, size = time.time(), 0, 0
    with ProcessPoolExecutor(a.jobs, max_tasks_per_child=24) as ex:
        waiting, left = {}, list(want)
        while left or waiting:
            while left and len(waiting) < a.jobs and time.time() - t0 < a.minutes * 60:
                b = left.pop(0)
                waiting[ex.submit(one, a, a.chart, FOLDER, b, todo[b])] = b
            if not waiting:
                break
            j = next(as_completed(waiting))
            b = waiting.pop(j)
            try:
                r = j.result()
                n, size = n + 1, size + r["bytes"]
            except Exception as e:
                print("block", b, "failed:", str(e)[:200], flush=True)
            if n % 20 == 0 or not (left or waiting):
                print(f"{n}/{len(want)} blocks, {size / 1e9:.2f} GB, {time.time() - t0:.0f} s", flush=True)


if __name__ == "__main__":
    main()
