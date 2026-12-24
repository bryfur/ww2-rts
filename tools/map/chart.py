#!/usr/bin/env python3
"""A further chart of the world: heights and land cover on a plane of its own, block by block, the sources read from the net as each block needs them.

    chart.py asia --work W --list                          how many blocks, of which kind
    chart.py asia --work W --hist H --only 48,38,49,40     these blocks (columns and rows from the south-west), or --place 114,24,124,40 (west, south, east, north), or all
    chart.py asia --work W --out asia.map --assemble       every block that is finished, put together

build.py does the work; this names the plane, the sources and how fine each block is. A block is 128 km. Where a ring of data/world/chart_asia.tsv touches it, it is made with
heights every 64 m and cover every 32 m (Copernicus GLO-30 and ESA WorldCover, each read at half its fineness), elsewhere with 256 m and 128 m (GLO-90 at half, WorldCover at an eighth).
What a block took from them is kept in W/raw (8 GB in all) and can go when the map is done. A finished block is kept, so the work may be stopped and taken up at any time; 4 blocks at once take 4 threads and 5 GB.
H holds what chart_past.py makes: towns39.tsv, villages.npy, past.tif, res/, history/. The shores of then: data/world/shores_NAME.tsv."""
import argparse, ctypes, json, math, os, subprocess, sys, time
from concurrent.futures import ProcessPoolExecutor, as_completed
import numpy as np, zstandard
import build as B
from osgeo import gdal
from pyproj import CRS, Transformer
from rasterio.features import rasterize
from rasterio.transform import from_origin
from scipy import ndimage as nd
from shapely import contains_xy
from shapely.geometry import Polygon, box as shape_box
from shapely.ops import transform

HERE = os.path.dirname(os.path.abspath(__file__))
# The same rows as `charts` in src/map/world.cpp: latitude and longitude of the middle, and metres added to x so that all of it lies in the square.
CHARTS = {"asia": dict(lat=22, lon=112, east=640000, then=1937, west=60, south=-10.6, right=179, north=64)}
FINE, COARSE = 9, 7                                            # finest level of a block
BLOCKS, SIDE = 64, B.ROOT / 64
for k, v in {"GDAL_DISABLE_READDIR_ON_OPEN": "EMPTY_DIR", "GDAL_HTTP_USERAGENT": "map-fetch/1", "CPL_VSIL_CURL_ALLOWED_EXTENSIONS": ".tif", "GDAL_HTTP_MAX_RETRY": "6", "GDAL_HTTP_RETRY_DELAY": "3",
             "GDAL_HTTP_MULTIPLEX": "YES", "GDAL_HTTP_TIMEOUT": "120", "GDAL_HTTP_CONNECTTIMEOUT": "30", "VSI_CACHE": "TRUE", "VSI_CACHE_SIZE": "20000000", "CPL_VSIL_CURL_CACHE_SIZE": "64000000", "GDAL_INGESTED_BYTES_AT_OPEN": "65536"}.items():
    gdal.SetConfigOption(k, v)


def use(name):
    """Point build.py at this chart's plane."""
    global NAME
    c, NAME = CHARTS[name], name
    B.PROJ = CRS.from_proj4(f"+proj=laea +lat_0={c['lat']} +lon_0={c['lon']} +x_0={c['east']} +datum=WGS84 +units=m +no_defs")
    B.WKT = B.PROJ.to_wkt()
    B.THEN, B.CLEARED, B.BACK_GRASS, B.BACK_WOODS = c["then"], ([0, 1], [35, 35]), 0.45, 0.05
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


RAW = None                                                     # folder/column_row of the block that is being made, for its sources as they came from the net


def warp(files, box, n, how, typ, nodata, overview="AUTO"):
    """What the net gives is kept once for each block (10 MB a fine one), so that a block can be made again in seconds when the rules for the past change."""
    f = RAW and files and "/vsicurl/" in files[0] and f"{RAW}_{'cover' if 'worldcover' in files[0] else 'height'}.zst"
    if not f:
        return warp_net(files, box, n, how, typ, nodata, overview)
    if os.path.exists(f):
        v = np.frombuffer(zstandard.decompress(open(f, "rb").read()), np.uint16 if typ == gdal.GDT_Float32 else np.uint8).reshape(n, n)
        if typ != gdal.GDT_Float32:
            return v.copy()
        h = v / 7.0 - 500
        # The map's numbers end at 6,053 m (codec.hpp). What stands higher is pressed together from 5,200 m on: Everest is 6,039 m high here, and still over everything else.
        return np.where(v == 65535, nodata, np.where(h > 5200, 5200 + (h - 5200) * 0.23, h)).astype(np.float32)
    v = warp_net(files, box, n, how, typ, nodata, overview)
    if v is None:
        return None
    q = np.where(v < -499, 65535, np.rint((np.clip(v, -499, 8850) + 500) * 7)).astype(np.uint16) if typ == gdal.GDT_Float32 else v
    with open(f + ".part", "wb") as o:
        o.write(zstandard.compress(np.ascontiguousarray(q).tobytes(), 9))
    os.replace(f + ".part", f)
    return warp(files, box, n, how, typ, nodata, overview)


def warp_net(files, box, n, how, typ, nodata, overview):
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


LAST = None                                                    # the ground of this block, for its slopes
bare_ground_, history_ = B.bare_ground, B.history


COARSER = ()                                                   # of a fine block: which of the eight round it are coarse, as steps (x, y)


def bare_ground(h, tree, built):
    global LAST
    h = bare_ground_(h, tree, built)
    if COARSER:
        # Within 2.5 km of a coarse neighbour the ground goes over to what that one can show: every fourth sample and a curve between them. So no step runs along the seam.
        n = h.shape[0]
        rough = nd.uniform_filter(h, 3, mode="nearest")[::4, ::4]
        soft = nd.zoom(rough, n / rough.shape[0], order=3, mode="mirror")       # corners on corners: n is 4 k + 1
        y, x = np.mgrid[0:n, 0:n].astype(np.float32)
        side = n - 1 - 2 * B.PAD
        x, y = (x - B.PAD) / side, (y - B.PAD) / side           # 0 to 1 in the block
        far = np.full((n, n), 9.0, np.float32)
        for i, j in COARSER:
            far = np.minimum(far, np.hypot(np.maximum(0, np.maximum(i - x, x - i - 1)), np.maximum(0, np.maximum(j - y, y - j - 1))))
        w = np.clip(far * SIDE / 2500, 0, 1)
        w = w * w * (3 - 2 * w)
        if soft.shape == h.shape:
            h = (soft + (h - soft) * w).astype(np.float32)
        else:
            print("the seam of a block was left as it is:", soft.shape, h.shape, flush=True)
    LAST = h
    return h


SHORES = {}


def shores(name, kinds):
    """Rings of data/world/shores_NAME.tsv in the chart's metres."""
    if name not in SHORES:
        fwd = Transformer.from_crs(4326, B.PROJ, always_xy=True)
        rows = [l.rstrip("\n").split("\t") for l in open(f"{HERE}/../../data/world/shores_{name}.tsv", encoding="utf-8") if l[0] != "#" and l.strip()]
        SHORES[name] = [(r[2] if len(r) < 5 or not r[4] else (r[2], float(r[4])), transform(fwd.transform, Polygon([tuple(map(float, p.split())) for p in r[1].split(";")]).segmentize(0.05))) for r in rows[1:]]
    return [q for q in SHORES[name] if q[0] in kinds or kinds == ("level",) and isinstance(q[0], tuple)]


def burnt(rings, box, n):
    """Those rings as a mask over n x n cells, their edges a little uneven; None where none comes near."""
    here = [g for _, g in rings if g.intersects(shape_box(*box))]
    if not here:
        return None
    r = (box[2] - box[0]) / n
    m = rasterize([(g, 1) for g in here], (n, n), transform=from_origin(box[0], box[3], r, r), dtype="uint8")[::-1] > 0
    if not m.any():
        return None
    # Read a little to one side, up to a kilometre in long waves: no shore runs straight from corner to corner.
    k = 8 if n % 8 == 0 else 1                                   # the waves on an eighth of the cells
    x, y = np.meshgrid(box[0] + (np.arange(n // k) + 0.5) * r * k, box[1] + (np.arange(n // k) + 0.5) * r * k)
    off = lambda s: nd.zoom(((B.smooth(x, y, 5200, s) - 0.5) * 2200 + (B.smooth(x, y, 1500, s + 1) - 0.5) * 900 + (B.smooth(x, y, 420, s + 2) - 0.5) * 300) / r, k, order=1, mode="nearest", grid_mode=True)
    i, j = np.clip(np.arange(n)[None] + off(95), 0, n - 1).astype(int), np.clip(np.arange(n)[:, None] + off(98), 0, n - 1).astype(int)
    return m[j, i]


def flood(src, box, n):
    """In place of build.flood_1939: land that was still sea."""
    return burnt(shores(NAME, ("sea",)), box, n)


def ponds(c, box):
    """What stood where fish ponds and salt pans of today lie; and lakes that are gone."""
    n = c.shape[0]
    r = (box[2] - box[0]) / n
    m = burnt(shores(NAME, ("lake",)), box, n)
    if m is not None:
        c[m] = B.WATER
    low = None
    for (_, level), g in shores(NAME, ("level",)):               # a lake that lay over ground which dykes keep dry today
        m = burnt([(None, g)], box, n)
        if m is None:
            continue
        if low is None:
            low = nd.uniform_filter(LAST, max(3, int(600 / (2 * r)) | 1), mode="nearest")[:-1, :-1].repeat(2, 0).repeat(2, 1)[:n, :n]
        lab, many = nd.label(m & ((low < level) | (c == B.WATER)))
        size = np.bincount(lab.ravel(), minlength=many + 1) * r * r
        size[0] = 0
        c[(size[lab] > 1.5e6) & (low < level)] = B.WATER
    for kind, cover in (("marsh", B.WETLAND), ("field", B.CROP), ("wood", B.TREE)):
        m = burnt(shores(NAME, (kind,)), box, n)
        if m is None:
            continue
        # Water that is wider than 1.2 km somewhere, or joined by more than a ditch to such water, is the sea, a lake or a river's mouth; long and narrow water is a river.
        wet = c == B.WATER
        k = max(1, int(600 / r))
        far = nd.distance_transform_edt(wet)
        lab, many = nd.label(far > 1.5)
        most = nd.maximum(far, lab, np.arange(many + 1)) if many else np.zeros(1)
        size = np.bincount(lab.ravel(), minlength=many + 1)
        great = (most > k) & (size > 0)
        great[0] = False
        long = size > 14 * np.maximum(most, 1) ** 2 * 3          # a river: much more water than its width would make as a pond
        stays = nd.binary_dilation((great | (long & (size * r * r > 1.5e6)))[lab], iterations=2) & wet
        salt = m & ~stays & (wet | (c == B.BARE) | (c == B.WETLAND) if kind != "field" else wet)
        c[salt] = cover
        if kind == "marsh":                                      # new fields by the shore were salt meadow, in patches
            x, y = np.meshgrid(box[0] + (np.arange(n) + 0.5) * r, box[1] + (np.arange(n) + 0.5) * r)
            c[m & (c == B.CROP) & (B.smooth(x, y, 3300, 91) * 0.6 + B.smooth(x, y, 700, 92) * 0.4 > 0.52)] = B.GRASS
    return c


def town_radius(people, *_):
    """How far a town of so many people reached in Asia: people lived closer together than in Europe, 210 to the hectare in a walled town of 100,000, 280 in the greatest. Our estimate."""
    d = np.clip(60 + 75 * np.log10(np.maximum(people, 1000) / 1000), 60, 280)
    return np.maximum(300.0, np.sqrt(people / d * 1e4 / np.pi) * 1.08)


def history(a, c, box, tally):
    """The towns as build.py does it; then the shares of wood and field of chart_past.py's past.tif."""
    # Bridges of today, up to 130 m wide: what is built between water and water is water again.
    wet = c == B.WATER
    c[nd.binary_closing(wet, np.ones((3, 3), bool), iterations=2) & ~wet & (c == B.BUILT)] = B.WATER
    B.kernels().scattered(ctypes.c_float(0.32), 14)
    # What comes where houses go: fields, or in the lands of jungle and rubber trees.
    f = a.hist + "/past.tif"
    x, y = (box[0] + box[2]) / 2, (box[1] + box[3]) / 2
    kind = warp_([gdal.Translate("", f, format="VRT", bandList=[5])], (x - 60000, y - 60000, x + 60000, y + 60000), 12, "near", gdal.GDT_Byte, 255) if os.path.exists(f) else np.zeros(1)
    B.BACK_GRASS, B.BACK_WOODS = (0.15, 1.0) if (kind == B.TREE).mean() > 0.5 else (0.45, 0.05)
    c = np.ascontiguousarray(history_(a, c, box, tally))
    if not os.path.exists(f):
        return c
    n = c.shape[0]
    m = n // B.HIST
    r = (box[2] - box[0]) / n
    bands = [warp_([gdal.Translate("", f, format="VRT", bandList=[k])], box, m, "bilinear" if k < 4 else "near", gdal.GDT_Byte, 255) for k in range(1, 7)]
    gy, gx = np.gradient(LAST[:-1, :-1], 2 * r)                 # two cells of cover to a sample of height
    steep = np.degrees(np.arctan(np.hypot(gx, gy)))
    k = B.HIST // 2
    steep = np.clip(steep[:m * k, :m * k].reshape(m, k, m, k).mean((1, 3)) * 1.6, 0, 90).astype(np.uint8)
    p = B.kernels().past
    p.argtypes = [ctypes.c_void_p, ctypes.c_int] + [ctypes.c_double] * 3 + [ctypes.c_int] + [ctypes.c_void_p] * 7
    p(B.ptr(c), n, box[0], box[1], r, B.HIST, *(B.ptr(np.ascontiguousarray(g)) for g in bands + [steep]))
    return ponds(c, box)


B.sources, B.warp, B.bare_ground, B.history, B.flood_1939, B.town_radius, B.COVER_ERROR = sources, warp, bare_ground, history, flood, town_radius, 0.05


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


def one(a, name, folder, b, leaf, coarser=()):
    global FOLDER, RAW, COARSER
    FOLDER, COARSER = folder, coarser
    use(name)
    RAW = f"{a.work}/raw/{b[0]}_{b[1]}"
    q = argparse.Namespace(**vars(a))
    q.leaf, q.dem = leaf, 30 if leaf == FINE else 90
    if leaf == FINE:
        have30 = have("dem90")
        HAVE["dem90"] = set()                                  # the finer source alone
        try:
            return raw(q, b) if a.raw else B.block(q, *b)
        finally:
            HAVE["dem90"] = have30
    return raw(q, b) if a.raw else B.block(q, *b)


def raw(a, b):
    """Only the sources of a block, for a later turn. The same windows as in build.block."""
    n = (1 << (a.leaf - 6)) * B.CELLS
    r, x0, y0 = SIDE / n, B.X0 + b[0] * SIDE, B.Y0 + b[1] * SIDE
    lo, hi = -(B.PAD + 0.5) * r, (n + B.PAD + 0.5) * r
    hbox, cbox = (x0 + lo, y0 + lo, x0 + hi, y0 + hi), (x0 - B.PAD * r, y0 - B.PAD * r, x0 + (n + B.PAD) * r, y0 + (n + B.PAD) * r)
    deg = B.lonlat_box(*hbox)
    h = B.warp(sources("", "dem90", 1, deg) + (sources("", "dem30", 1, deg) if a.dem == 30 else []), hbox, n + 1 + 2 * B.PAD, "bilinear", gdal.GDT_Float32, -9999)
    if h is not None:
        B.warp(sources("", "cover", 3, deg), cbox, 2 * (n + 2 * B.PAD), "near", gdal.GDT_Byte, 0)
    return {"bytes": sum(os.path.getsize(f) for f in (RAW + "_height.zst", RAW + "_cover.zst") if os.path.exists(f)), "tiles": 0, "top": False}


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
    p.add_argument("--raw", action="store_true", help="only fetch what these blocks are made of")
    p.add_argument("--list", action="store_true")
    p.add_argument("--assemble", action="store_true")
    p.add_argument("--out")
    p.add_argument("--minutes", type=float, default=1e9, help="begin no block after so long")
    a = p.parse_args()
    a.src, a.beside, a.join, a.edge = a.hist or "", None, None, False
    c = use(a.chart)
    FOLDER = a.work + "/../src"
    os.makedirs(a.work + "/raw", exist_ok=True)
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
    want = [b for b in todo if (not os.path.exists(f"{a.work}/raw/{b[0]}_{b[1]}_height.zst") if a.raw else b not in done) and (not a.fine or todo[b] == FINE)]
    if a.only:
        x0, y0, x1, y1 = map(int, a.only.split(","))
        want = [b for b in want if x0 <= b[0] <= x1 and y0 <= b[1] <= y1]
    if a.place:
        w, s, e, n = map(float, a.place.split(","))
        back = Transformer.from_crs(B.PROJ, 4326, always_xy=True)
        mid = {b: back.transform(B.X0 + (b[0] + 0.5) * SIDE, B.Y0 + (b[1] + 0.5) * SIDE) for b in want}
        want = [b for b in want if w <= mid[b][0] <= e and s <= mid[b][1] <= n]
    want.sort(key=lambda b: (-todo[b], b[1], b[0]))
    log = f"{a.hist}/res/done.jsonl"
    if a.hist and not a.raw and os.path.exists(log):               # chart_past.py may still be at its reservoirs: as many as there are
        json.dump([r for r in map(json.loads, open(log)) if "box" in r], open(f"{a.hist}/res/list.json", "w"))
        json.dump([], open(f"{a.hist}/res/mines.json", "w"))
    t0, n, size = time.time(), 0, 0
    with ProcessPoolExecutor(a.jobs, max_tasks_per_child=24) as ex:
        waiting, left = {}, list(want)
        while left or waiting:
            while left and len(waiting) < a.jobs and time.time() - t0 < a.minutes * 60:
                b = left.pop(0)
                coarser = [(i, j) for i in (-1, 0, 1) for j in (-1, 0, 1) if todo.get((b[0] + i, b[1] + j)) == COARSE] if todo[b] == FINE else []
                waiting[ex.submit(one, a, a.chart, FOLDER, b, todo[b], coarser)] = b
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
