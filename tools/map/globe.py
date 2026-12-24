#!/usr/bin/env python3
"""The whole earth in one file: globe.py --src SRC --world DIR --cover europe.cover --out world.globe [--again STEP,...]

SRC as fetch.py leaves it; DIR: etopo60.nc, hilda1939_world.tif, ne_10m_glaciated_areas.zip, ne_10m_antarctic_ice_shelves_polys.zip,
ne_10m_lakes_historic.zip; europe.cover from out/globe. In the container, six minutes, 12 GB of memory. Each step leaves its picture in DIR/steps and
is not made again unless named (--again all, or land, shade, cover, ground, area, lines, snow).

Longitude and latitude in squares: column 0 begins at 180 W, row 0 at the south pole. Little endian:
  "WW2GLOB1", u32 images, chunks, tables
  images x {char name[8], u32 width, height, channels, levels, layers}         each level half as large as the one before
  chunks x {u32 image, level, first row (the layers one above the other), rows, u64 at, u64 bytes}      zstd of bytes; each less its left neighbour's, except in `area`
  tables x {char name[8], u64 at, u64 bytes, u64 bytes unpacked}
Chunks lie in the order in which they are wanted: whoever reads from the start has the whole earth coarse after 2 MB, then finer.
  shade  8192 x 4096 x 1   light on the relief from the north-west, 128 on flat land
  coast  8192 x 4096 x 1   kilometres to the shore, 128 + 127 / 40 a km, more on land; lakes are water
  cover  4096 x 2048 x 4   shares of wood, corn, bare, ice; the rest is grass
  ground 4096 x 2048 x 4   height (128 + 127 x root of h / 9000), needles among the trees, how dry, how much of the wood is rain forest
  area   4096 x 2048 x 2   u16: a row of the table `areas`, 0 nobody's; runs out some way into the sea, so that shores have an owner
  snow   360 x 180 x 1, 12 layers      snow lying in the middle of each month, 1939 to 1945; on the sea: pack ice
  areas  text, a line each from 1 on: unit of owners.tsv, then the rows of cuts.tsv that cover this piece of it, the last goes first
  borders  u32 n, n x {u16 area, u16 the other, u32 points, points x {i32 lon, lat in 1e-6 degrees}}
  rivers   u32 n, n x {u16 rank, u16 0, u32 points, points x {i32 lon, lat}}
  south  u32 rows, then rows x 8192 x u16: for each kilometre of Europe's plane, from its south-west corner, a row of `areas`; 0 sea, 65535 not between 17 W and 60 E, 20 N and 34 N
  towns  text, a line each: lon, lat, rank (0 the greatest), today's people, name of 1936, name of 1939; none on Europe's chart, which has its own
Heights: ETOPO 2022 (NOAA, public domain). Land cover of 1939: HILDA+ 1.0 (Winkler et al. 2021, CC BY 4.0), in Europe the chart's own. Shores, lakes, rivers,
ice, units: Natural Earth (public domain). Snow and drought: Twentieth Century Reanalysis v3 (NOAA, public domain)."""
import argparse, os, struct, time
import numpy as np, zstandard, fiona
from concurrent.futures import ThreadPoolExecutor
from osgeo import gdal
from rasterio import features
from rasterio.transform import from_origin
from scipy import ndimage as nd
from shapely.geometry import LineString, Polygon, box, shape
from shapely.ops import linemerge
gdal.UseExceptions()
W, H = 21600, 10800                     # squares of a minute, about the finest the sources have
KM = 1.8553                             # of a minute along a meridian
NEW_LAKES = 1939                        # reservoirs filled later are left out
# Reservoirs whose year Natural Earth lacks or has wrong, and natural lakes among them whose year is that of a dam at their outlet.
OLD = {"Lake Zaysan", "Lake Kovdozero", "Koitere", "Rikkavesi", "Lake Il'Men'", "Oulujärvi", "Umbozero Lake", "Akkajaure", "Southern Indian Lake", "Cedar Lake", "Lower Arrow Lake", "Ozero Kubenskoye", "Lake Pukaki", "Lake Manapouri", "Lake Te Anau", "Lake Hawea"}
NEW = {"Buhayrat ath Tharthar", "Réservoir de La Grande 2"}
HERE = os.path.dirname(os.path.abspath(__file__)) + "/../../"
say = lambda *a: print(f"{time.process_time():6.0f} s", *a, flush=True)


def table(name):
    rows = [l.rstrip("\n").split("\t") for l in open(HERE + "data/world/" + name, encoding="utf-8") if l[0] != "#" and l.strip()]
    return [dict(zip(rows[0], r + [""] * len(rows[0]))) for r in rows[1:]]


def rows_of(n):
    """Latitude of the middle of each of n rows."""
    return -90 + (np.arange(n) + 0.5) * 180 / n


def raster(shapes, dtype="uint8", touched=False):
    """Burn (shape, value) into the fine grid, row 0 south."""
    shapes = list(shapes)
    if not shapes:
        return np.zeros((H, W), dtype)
    return features.rasterize(shapes, (H, W), transform=from_origin(-180, 90, 360 / W, 180 / H), all_touched=touched, dtype=dtype)[::-1]


def polygons(path):
    with fiona.open("zip://" + path) as f:
        for q in f:
            yield shape(q["geometry"]), q["properties"]


def spread(v, sigma):
    """A round blur of so many km on a grid of the whole earth, wide where the meridians crowd together."""
    h, w = v.shape
    km = 180 / h * 60 * KM
    v = nd.gaussian_filter1d(v, sigma / km, axis=0, mode="nearest")
    out = np.empty_like(v)
    for a in range(0, h, 32):
        c = max(0.05, np.cos(np.radians(rows_of(h)[min(a + 16, h - 1)])))
        out[a:a + 32] = nd.gaussian_filter1d(v[a:a + 32], min(sigma / km / c, w / 8), axis=1, mode="wrap")
    return out


def sample(v, w, h):
    """The fine grid read at the middles of w x h squares, between its four nearest."""
    y, x = (np.arange(h) + 0.5) * v.shape[0] / h - 0.5, (np.arange(w) + 0.5) * v.shape[1] / w - 0.5
    j, i = np.clip(y.astype(int), 0, v.shape[0] - 2), np.clip(x.astype(int), 0, v.shape[1] - 2)
    fy, fx = (y - j).astype(np.float32), (x - i).astype(np.float32)
    out = np.empty((h, w), np.float32)

    def part(a):
        b = slice(a, a + 256)
        A, B = v[j[b]], v[j[b] + 1]
        s = A[:, i] * (1 - fx) + A[:, i + 1] * fx
        n = B[:, i] * (1 - fx) + B[:, i + 1] * fx
        out[b] = s * (1 - fy[b, None]) + n * fy[b, None]
    with ThreadPoolExecutor(6) as ex:
        list(ex.map(part, range(0, h, 256)))
    return out


def bands(f, margin=80, step=600):
    """f(rows with a margin, the cosine of their latitude, how much of it is margin) for each ten degrees, wrapped round at the sides, six at a time."""
    def one(a):
        lo, hi = max(0, a - margin), min(H, a + step + margin)
        return a, f(lo, hi, max(0.06, np.cos(np.radians(rows_of(H)[a + step // 2]))))[a - lo:a - lo + step]
    with ThreadPoolExecutor(4) as ex:
        for a, v in ex.map(one, range(0, H, step)):
            yield a, v


# ---- the steps

def land(a):
    """Kilometres to the shore on the fine grid, above 0 on land."""
    v = a.src + "/vectors/"
    all_ = [g for g, _ in polygons(v + "ne_10m_land.zip")]
    parts = [p for g in all_ for p in getattr(g, "geoms", [g])]
    mask = raster([(p, 1) for p in parts])
    lakes = []
    for g, p in polygons(v + "ne_10m_lakes.zip"):
        n, year = p["name"], p["year"] or -99
        if p["featurecla"] == "Reservoir" and n not in OLD and (year > NEW_LAKES or n in NEW) or (n or "").startswith(("Aral", "South Aral", "North Aral", "Lake Chad")):
            continue
        lakes.append((g, 1))
    lakes += [(g, 1) for g, p in polygons(a.world + "/ne_10m_lakes_historic.zip") if p["name"] in ("Aral Sea", "Lake Chad", "Lop Nur")]
    water = raster(lakes)
    mask[water > 0] = 0
    say("land:", len(parts), "pieces,", len(lakes), "lakes")
    # Islands by themselves in the ocean are drawn at least three kilometres wide: a base in the Pacific must not get lost.
    small = [p for p in parts if p.area * 12300 * np.cos(np.radians(p.centroid.y)) < 90]
    big = raster([(p, 1) for p in parts if p.area * 12300 * np.cos(np.radians(p.centroid.y)) >= 90])
    near = nd.maximum_filter(big[::4, ::4], 9)
    n = 0
    for p in small:
        x, y = p.centroid.x, p.centroid.y
        j, i = int((y + 90) * 60), int((x + 180) * 60)
        if near[min(j // 4, H // 4 - 1), min(i // 4, W // 4 - 1)] or p.area * 12300 < 0.8 or abs(y) > 66:
            continue
        r, c = 3.0 / KM, np.cos(np.radians(y))
        yy, xx = np.mgrid[-4:5, -8:9]
        on = np.hypot(yy, xx * c) <= r
        mask[np.clip(j + yy[on], 0, H - 1), (i + xx[on]) % W] = 1
        n += 1
    say("land:", n, "small islands made to be seen")
    out = np.empty((H, W), np.float32)
    P = 1400

    def dist(lo, hi, c):
        m = np.pad(mask[lo:hi] > 0, ((0, 0), (P, P)), mode="wrap")
        m[0, 0], m[0, 1] = True, False                      # there is always some of both
        d = nd.distance_transform_edt(m, (1, c)) - nd.distance_transform_edt(~m, (1, c))
        d = np.where(d > 0, d - 0.5, d + 0.5).astype(np.float32)
        return nd.gaussian_filter(np.clip(d, -30, 30), 0.75)[:, P:-P]
    for y, v in bands(dist):
        out[y:y + v.shape[0]] = v * KM
    return out


def heights(a):
    return gdal.Open(f'NETCDF:"{a.world}/etopo60.nc":z').ReadAsArray()[::-1].astype(np.float32) if a.z is None else a.z


def shade(a):
    """Light from the north-west on the relief, as shaders/terrain.frag has it from high up: 1 is what flat land gets."""
    z = heights(a)
    sun = np.array([-0.55, 0.55, 0.62]) / np.linalg.norm([-0.55, 0.55, 0.62])
    out = np.empty((H, W), np.float32)

    def lit(lo, hi, c):
        q = np.pad(z[lo:hi], ((0, 0), (8, 8)), mode="wrap")
        sea = q < 0
        q = nd.gaussian_filter(np.where(sea, q * 0.55, q), (1.1, 1.1 / c))
        gy, gx = np.gradient(q, KM * 1000, axis=0) * 7.5, np.gradient(q, KM * 1000 * c, axis=1) * 7.5
        n = 1 / np.sqrt(gx * gx + gy * gy + 1)
        return (np.maximum(0, (-gx * sun[0] - gy * sun[1] + sun[2]) * n) / sun[2])[:, 8:-8]
    for y, v in bands(lit, 20):
        out[y:y + v.shape[0]] = v
    out = nd.gaussian_filter(out, 0.7, mode="wrap")
    return np.clip(sample(out, 8192, 4096) * 128, 0, 255).astype(np.uint8)


def in_chart(w, h):
    """Where a square of the globe lies on Europe's chart (map metres), and how far it is inside it: 0 at its edge, 1 from some 300 km on."""
    from pyproj import Transformer
    lon, lat = np.meshgrid(-180 + (np.arange(w) + 0.5) * 360 / w, rows_of(h))
    deep = np.clip(np.minimum.reduce([(lon + 25) * 0.62, (60 - lon) * 0.62, lat - 34, 72 - lat]) / 2.7, 0, 1).astype(np.float32)
    deep = deep * deep * (3 - 2 * deep)
    x, y = Transformer.from_crs(4326, "+proj=laea +lat_0=52 +lon_0=20 +datum=WGS84 +units=m", always_xy=True).transform(np.where(deep > 0, lon, 20), np.where(deep > 0, lat, 52))
    return deep, x, y


def shares(a, w, h):
    """Shares of HILDA+'s classes in each square."""
    f = gdal.Open(a.world + "/hilda1939_world.tif")
    v = f.ReadAsArray()[::-1]
    r, c = (np.arange(h + 1) * v.shape[0] // h), (np.arange(w) * v.shape[1] // w)
    sets = {"wood": (40, 41, 42, 43, 44, 45), "needles": (41, 43), "mixed": (45,), "rain": (42,), "corn": (22, 11), "bare": (66,), "grass": (33, 55)}
    out = {k: np.zeros((h, w), np.float32) for k in sets}

    def part(j0):
        for j in range(j0, min(j0 + 64, h)):
            s = v[r[j]:r[j + 1]]
            for k, cl in sets.items():
                out[k][j] = np.add.reduceat(np.isin(s, cl).sum(0).astype(np.int32), c)
    with ThreadPoolExecutor(6) as ex:
        list(ex.map(part, range(0, h, 64)))
    n = np.maximum(out["wood"] + out["corn"] + out["bare"] + out["grass"], 0)
    return out, n


def means(a, name, months=False):
    """1 degree by 1 degree, row 0 south, column 0 at 180 W: the mean of 1939 to 1945, or of each month."""
    sums, n = np.zeros((12, 180, 360)), np.zeros(12)
    for y in range(1939, 1946):
        ds = gdal.Open(f'NETCDF:"{a.src}/weather/{name}.{y}.nc":{name.split(".")[0]}')
        days = 366 if y % 4 == 0 else 365
        layers = ds.RasterCount // days
        b = ds.GetRasterBand(1)
        scale, offset, none = b.GetScale() or 1, b.GetOffset() or 0, b.GetNoDataValue()
        gt = ds.GetGeoTransform()
        for m in range(12):
            for d in (4, 14, 24):
                v = ds.GetRasterBand((int(m * 30.4) + d) * layers + 1).ReadAsArray().astype(np.float64)
                v = np.where(v == none, 0, v * scale + offset)
                lon, lat = -180 + np.arange(360) + 0.5, rows_of(180)
                i, j = ((lon % 360 - gt[0]) / gt[1]).astype(int) % v.shape[1], np.clip(((lat - gt[3]) / gt[5]).astype(int), 0, v.shape[0] - 1)
                sums[m] += v[np.ix_(j, i)]
                n[m] += 1
    out = (sums / n[:, None, None]).astype(np.float32)
    return out if months else out.mean(0)


def cover(a):
    w, h = 4096, 2048
    s, n = shares(a, w, h)
    k = {q: np.where(n > 0, s[q] / np.maximum(n, 1), 0) for q in s}
    say("cover: classes counted")
    # Where the source has only water the nearest land's, so that no shore is lined with nothing.
    ij = nd.distance_transform_edt(n < 6, return_distances=False, return_indices=True)
    k = {q: v[ij[0], ij[1]] for q, v in k.items()}
    ice = raster([(g, 1) for g, _ in polygons(a.world + "/ne_10m_glaciated_areas.zip")] + [(g, 1) for g, _ in polygons(a.world + "/ne_10m_antarctic_ice_shelves_polys.zip")] + [(box(-180, -90, 180, -60), 1)]).astype(np.float32)
    ice = np.clip(sample(nd.gaussian_filter(ice, 1.8), w, h), 0, 1)
    deep, x, y = in_chart(w, h)
    raw = np.fromfile(a.cover, np.uint8)[8:]
    e = raw[:4096 * 4096 * 8].reshape(4096, 4096, 8)
    look = raw[4096 * 4096 * 8:]
    ls = int(np.sqrt(len(look) / 2))
    look = look.reshape(ls, ls, 2)
    root, x0, y0 = 8192000.0, -4096000.0, -3686400.0
    j, i = np.clip(((y - y0) / 2000).astype(int), 0, 4095), np.clip(((x - x0) / 2000).astype(int), 0, 4095)
    at = [nd.uniform_filter(e[:, :, q].astype(np.float32), 5)[j, i] for q in range(8)]
    dry_land = np.maximum(255 - at[0], 1)
    ok = (at[0] < 230) & (deep > 0)
    far = nd.distance_transform_edt(~ok, return_distances=False, return_indices=True)
    here = lambda *q: np.clip(sum(at[c] for c in q) / dry_land, 0, 1)[far[0], far[1]]
    mix = lambda v, u: v * (1 - deep) + u * deep
    # The two sources do not count alike: what one calls grass is half wood to the other. Within the chart's rim the difference is measured, broadly, and
    # taken along beyond it, less and less over a thousand kilometres, so that no forest ends along the edge of the chart.
    rim = np.where(ok & (deep > 0), 1.0, 0.0).astype(np.float32) * np.exp(-3 * deep)
    out_km = nd.distance_transform_edt(~ok) * 180 / h * 60 * KM * np.maximum(np.cos(np.radians(rows_of(h)))[:, None], 0.3)
    fade = np.exp(-(out_km / 650) ** 2).astype(np.float32)
    weight = spread(rim, 260) + 1e-6

    def like(name, *there):
        off = spread((here(*there) - k[name]) * rim, 260) / weight * fade
        # More of it grows where there is some already; less takes away in the same measure.
        return np.clip(np.where(off > 0, k[name] + off * np.clip(0.35 + 1.3 * k[name], 0, 1), k[name] * (1 + off / np.maximum(spread(k[name], 260), 0.05))), 0, 1)
    w2, c2, b2 = like("wood", 1), like("corn", 2, 3), like("bare", 5)
    over = np.maximum(w2 + c2 + b2, 1)
    wood, corn, bare = mix(w2 / over, here(1)), mix(c2 / over, here(2, 3)), mix(b2 / over, here(5))
    ice = mix(ice, here(6))
    # How dry: from the water in the soil, and in Europe the chart's own kinds of land (south, Russia).
    soil = np.clip((0.27 - means(a, "soilw")) / 0.13, 0, 1).astype(np.float32)
    dry = sample(soil, w, h)
    dry = np.maximum(spread(dry, 90), np.clip(1.5 * spread(k["bare"] * (np.abs(rows_of(h)) < 52)[:, None], 160), 0, 1))
    lj, li = np.clip((j * 2000 // int(root / ls)), 0, ls - 1), np.clip((i * 2000 // int(root / ls)), 0, ls - 1)
    kind = look[lj, li, 0] & 7
    style = np.where(kind == 3, 1.0, np.where(kind == 7, 0.45, 0.0)).astype(np.float32)
    style = nd.gaussian_filter(style, 14)               # the chart's kinds of land end along lines; seen from afar that would be a stripe
    dry = mix(np.clip(dry + spread((style - dry) * rim, 260) / weight * fade, 0, 1), style)
    needles = np.where(k["wood"] > 0.02, (k["needles"] + 0.5 * k["mixed"]) / np.maximum(k["wood"], 0.02), 0)
    lat = np.abs(rows_of(h))[:, None]
    needles = np.where(k["wood"] > 0.02, needles, np.clip((lat - 45) / 15, 0, 1))
    needles = mix(nd.gaussian_filter(needles, 1.5), look[lj, li, 1] / 255.0)
    rain = nd.gaussian_filter(np.where(k["wood"] > 0.02, k["rain"] / np.maximum(k["wood"], 0.02), 0), 2) * np.clip((32 - lat) / 8, 0, 1)
    height = sample(heights(a), w, h)
    # Two gaps of the source: Antarctica is ice, and Formosa, of which it knows nothing, wooded hills over fields.
    south = rows_of(h) < -60
    wood[south] = corn[south] = bare[south] = 0
    lon = -180 + (np.arange(w) + 0.5) * 360 / w
    f = np.ix_((rows_of(h) > 21.8) & (rows_of(h) < 25.4), (lon > 119.9) & (lon < 122.2))
    wood[f] = np.clip((height[f] - 120) / 300, 0, 0.9)
    corn[f], bare[f], dry[f], rain[f] = 0.8 * (1 - wood[f]), 0, 0.1, 0.5
    height = 128 + 127 * np.sign(height) * np.sqrt(np.minimum(np.abs(height) / 9000, 1))
    byte = lambda *v: np.stack([np.clip(q * 255 + 0.5, 0, 255).astype(np.uint8) for q in v], -1)
    np.save(a.steps + "/ground.npy", np.concatenate([np.clip(height, 0, 255).astype(np.uint8)[..., None], byte(needles, dry, rain * (1 - deep))], -1))
    total = np.maximum(wood + corn + bare + ice, 1)
    return byte(wood / total, corn / total, bare / total, ice / total)


def areas(a):
    """The units of owners.tsv, cut by cuts.tsv, on the fine grid; and what each number is."""
    rows = table("owners.tsv")
    number = {r["adm1"]: i + 1 for i, r in enumerate(rows)}
    units = [(g, number[p["adm1_code"]]) for g, p in polygons(a.src + "/vectors/ne_10m_admin_1_states_provinces.zip") if p["adm1_code"] in number]
    units.sort(key=lambda q: -q[0].area)
    grid = raster([q for q in units if q[0].area < 0.02], "uint16", True)          # small islands wherever they touch a square, but never over a greater land
    great = raster([q for q in units if q[0].area >= 0.02], "uint16")
    grid = np.where(great, great, grid)
    what = [None] + [(r["adm1"], ()) for r in rows]
    index = {w: i for i, w in enumerate(what)}
    say("area:", len(units), "units")
    for c in table("cuts.tsv"):
        pts = [tuple(float(v) for v in p.split()) for p in c["points"].split(";")]
        if c["form"] == "area":
            g = Polygon(pts).buffer(0)
        else:
            g = LineString(pts).buffer(float(c["width_km"]) / 111)
        x0, y0, x1, y1 = g.bounds
        i0, i1, j0, j1 = int((x0 + 180) * 60) - 1, int((x1 + 180) * 60) + 2, int((y0 + 90) * 60) - 1, int((y1 + 90) * 60) + 2
        i0, j0 = max(i0, 0), max(j0, 0)
        part = grid[j0:j1, i0:i1]
        m = features.rasterize([(g, 1)], part.shape, transform=from_origin(-180 + i0 / 60, -90 + (j0 + part.shape[0]) / 60, 1 / 60, 1 / 60))[::-1] > 0
        for n in np.unique(part[m]):
            if n and any(u == what[n][0] or u[-1] == "*" and what[n][0].startswith(u[:-1]) for u in c["adm1"].split(";")):
                new = (what[n][0], what[n][1] + (c["id"],))
                if new not in index:
                    index[new] = len(what)
                    what.append(new)
                part[m & (part == n)] = index[new]
    say("area:", len(what) - 1, "pieces")
    # Land that no unit covers goes to the nearest one.
    shore = np.load(a.steps + "/land.npy", mmap_mode="r")
    bare = (grid == 0) & (shore > -3)
    P = 60

    def fill(lo, hi, c):
        g = np.pad(grid[lo:hi], ((0, 0), (P, P)), mode="wrap")
        if not g.any():
            return g[:, P:-P]
        i = nd.distance_transform_edt(g == 0, (1, c), return_distances=False, return_indices=True)
        return g[i[0], i[1]][:, P:-P]
    out = grid.copy()
    for y, v in bands(fill, 60):
        b = bare[y:y + v.shape[0]]
        out[y:y + v.shape[0]][b] = v[b]
    open(a.steps + "/areas.txt", "w", encoding="utf-8").write("".join("\t".join((w[0],) + w[1]) + "\n" for w in what[1:]))
    return out


def area_small(a):
    grid = np.load(a.steps + "/area.npy", mmap_mode="r")
    w, h = 4096, 2048
    y, x = ((np.arange(h) + 0.5) * H / h).astype(int), ((np.arange(w) + 0.5) * W / w).astype(int)
    v = np.asarray(grid[y])[:, x]
    d, ij = nd.distance_transform_edt(v == 0, return_indices=True)
    v = np.where(d < 9, v[ij[0], ij[1]], 0).astype("<u2")
    return v.view(np.uint8).reshape(h, w, 2)


def borders(a):
    """The lines between areas, along the edges of the fine grid, their steps taken out."""
    g = np.load(a.steps + "/area.npy", mmap_mode="r")
    g = np.asarray(g).astype(np.int64)
    A, B = g, np.roll(g, -1, 1)
    j, i = np.nonzero((A != B) & (A > 0) & (B > 0))
    segs = [np.stack([A[j, i], B[j, i], i + 1, j, i + 1, j + 1], 1)]
    A, B = g[:-1], g[1:]
    j, i = np.nonzero((A != B) & (A > 0) & (B > 0))
    segs.append(np.stack([A[j, i], B[j, i], i, j + 1, i + 1, j + 1], 1))
    s = np.concatenate(segs)
    s[:, :2] = np.sort(s[:, :2], 1)
    s = s[np.lexsort((s[:, 1], s[:, 0]))]
    say("borders:", len(s), "edges")
    cut = np.nonzero(np.any(np.diff(s[:, :2], axis=0) != 0, 1))[0] + 1
    out, points = [], 0
    for r in np.split(s, cut):
        m = linemerge([LineString([(q[2], q[3]), (q[4], q[5])]) for q in r]) if len(r) > 1 else LineString([(r[0][2], r[0][3]), (r[0][4], r[0][5])])
        for l in getattr(m, "geoms", [m]):
            c = np.asarray(l.coords)
            if len(c) > 2:                      # through the middles of the edges: a slope of steps becomes a straight line
                c = np.concatenate([c[:1], (c[1:] + c[:-1]) / 2, c[-1:]])
                if len(c) > 5:
                    c[1:-1] = (c[:-2] + 2 * c[1:-1] + c[2:]) / 4
            c = np.asarray(LineString(c).simplify(0.45).coords)
            q = np.rint(np.stack([-180 + c[:, 0] / 60, -90 + c[:, 1] / 60], 1) * 1e6).astype("<i4")
            out.append(struct.pack("<HHI", int(r[0][0]), int(r[0][1]), len(q)) + q.tobytes())
            points += len(q)
    say("borders:", len(out), "lines,", points, "points")
    return struct.pack("<I", len(out)) + b"".join(out)


def rivers(a):
    out = []
    for g, p in polygons(a.src + "/vectors/ne_10m_rivers_lake_centerlines.zip"):
        if p["featurecla"] != "River" or p["scalerank"] > 7 or g is None:
            continue
        for l in getattr(g, "geoms", [g]):
            q = np.rint(np.asarray(l.simplify(0.008).coords)[:, :2] * 1e6).astype("<i4")
            if len(q) > 1:
                out.append(struct.pack("<HHI", int(p["scalerank"]), 0, len(q)) + q.tobytes())
    say("rivers:", len(out))
    return struct.pack("<I", len(out)) + b"".join(out)


def south(a):
    """Whose land it is south of Europe, by kilometres of the chart's plane."""
    from pyproj import Transformer
    back = Transformer.from_crs("+proj=laea +lat_0=52 +lon_0=20 +datum=WGS84 +units=m", 4326, always_xy=True)
    area, shore = np.load(a.steps + "/area.npy", mmap_mode="r"), np.load(a.steps + "/land.npy", mmap_mode="r")
    rows = 2816
    out = np.full((rows, 8192), 65535, "<u2")

    def part(j):
        x, y = np.meshgrid(-4096000.0 + (np.arange(8192) + 0.5) * 1000, -3686400.0 + (np.arange(j, min(j + 128, rows)) + 0.5) * 1000)
        lon, lat = back.transform(x, y)
        inside = np.isfinite(lon) & (lon > -17) & (lon < 60) & (lat > 20) & (lat < 34)
        v, u = np.clip(((np.where(inside, lat, 0) + 90) * 60).astype(int), 0, H - 1), np.clip(((np.where(inside, lon, 0) + 180) * 60).astype(int), 0, W - 1)
        got = np.where(shore[v, u] > 0, area[v, u], 0)
        out[j:j + 128][inside] = got[inside]
    with ThreadPoolExecutor(4) as ex:
        list(ex.map(part, range(0, rows, 128)))
    say("south:", int(((out > 0) & (out < 65535)).sum()), "km2 of land,", len(np.unique(out)) - 2, "areas")
    return struct.pack("<I", rows) + out.tobytes()


def towns(a):
    """Natural Earth's towns by the names of the time (data/world/names.tsv); those that did not exist yet left out."""
    then = {r["ne_id"]: r for r in table("names.tsv")}
    short = lambda n: n.split(" (")[0].strip()
    out, gone = [], 0
    for g, p in polygons(a.src + "/vectors/ne_10m_populated_places.zip"):
        p = {k.lower(): v for k, v in p.items()}
        r = then.get(str(int(p["ne_id"])))
        if r and r["name_1936"] == "-":
            gone += 1
            continue
        if (-25 < g.x < 60 and 34 < g.y < 72) or p["scalerank"] > 8:
            continue
        one = short(r["name_1936"]) if r and r["name_1936"] else p["name"]
        out.append((p["scalerank"], -(p["pop_max"] or 0), g.x, g.y, one, short(r["name_1939"]) if r and r["name_1939"] else one))
    out.sort()
    say("towns:", len(out), ",", len(then), "with names of the time,", gone, "not there yet")
    return "".join(f"{x:.4f}\t{y:.4f}\t{k}\t{-n}\t{one}\t{two}\n" for k, n, x, y, one, two in out).encode()


def snow(a):
    d = means(a, "snod", True)                          # metres, for each month
    say("snow: most", float(d.max()), "m; January at Moscow", float(d[0][145, 217]), "Chicago", float(d[0][131, 92]), "North Pole", float(d[0][178, 100]))
    return np.clip(d / 0.12 * 255, 0, 255).astype(np.uint8)


def main():
    p = argparse.ArgumentParser()
    for n in ("src", "world", "cover", "out"):
        p.add_argument("--" + n, required=True)
    p.add_argument("--again", default="")
    a = p.parse_args()
    a.steps, a.z = a.world + "/steps", None
    os.makedirs(a.steps, exist_ok=True)
    again = a.again.split(",")

    def step(name, make):
        f = f"{a.steps}/{name}.npy"
        if not os.path.exists(f) or name in again or "all" in again:
            np.save(f, make(a))
            say(name, "made")
        return np.load(f, mmap_mode="r")
    shore = step("land", land)
    if not all(os.path.exists(f"{a.steps}/{n}.npy") for n in ("shade", "cover")) or {"shade", "cover", "all"} & set(again):
        a.z = heights(a)
    images = {"shade": step("shade", shade), "cover": step("cover", cover)}
    a.z = None
    step("area", areas)
    images["coast"] = np.clip(128.5 + sample(np.asarray(shore), 8192, 4096) * 127 / 40, 0, 255).astype(np.uint8)
    images["ground"] = np.load(a.steps + "/ground.npy")
    images["area"] = area_small(a)
    images["snow"] = step("snow", snow)
    tables = {"areas": open(a.steps + "/areas.txt", "rb").read(), "towns": towns(a), "south": south(a)}
    for name, f in (("borders", borders), ("rivers", rivers)):
        path = f"{a.steps}/{name}.bin"
        if not os.path.exists(path) or "lines" in again or "area" in again or "all" in again:
            open(path, "wb").write(f(a))
        tables[name] = open(path, "rb").read()
    # Each image with its coarser levels, cut into chunks of about a megabyte.
    order, head = ["area", "ground", "coast", "cover", "snow", "shade"], []
    chunks = []
    for n, name in enumerate(order):
        v = np.asarray(images[name])
        layers = v.shape[0] if name == "snow" else 1
        v = v.reshape(-1, v.shape[-1], 1) if name in ("snow", "shade", "coast") else v
        level, levels = v, 1
        h, w = v.shape[0] // layers, v.shape[1]
        while True:
            hh = level.shape[0]
            rows = max(1, min(hh, 1 << 20 if name == "snow" else (1 << 20) // (level.shape[1] * level.shape[2])))
            for y in range(0, hh, rows):
                q = level[y:y + rows]
                if name != "area":
                    q = np.concatenate([q[:, :1], q[:, 1:] - q[:, :-1]], 1)         # bytes go round
                chunks.append(((max(level.shape[1] // 1024, 1), levels > 0, n, y), n, levels - 1, y, q.shape[0], q.tobytes()))
            if name in ("area", "snow") or level.shape[1] <= 16:
                break
            f = level.astype(np.uint16)
            level = ((f[::2, ::2] + f[1::2, ::2] + f[::2, 1::2] + f[1::2, 1::2] + 2) // 4).astype(np.uint8)
            levels += 1
        head.append(struct.pack("<8s5I", name.encode(), w, h, v.shape[2], levels, layers))
    chunks.sort(key=lambda c: c[0])
    with ThreadPoolExecutor(6) as ex:
        packed = list(ex.map(lambda c: zstandard.compress(c[5], 17), chunks))
        more = {k: zstandard.compress(v, 19) for k, v in tables.items()}
    at = 8 + 12 + 28 * len(head) + 32 * len(chunks) + 32 * len(more)
    index, body = [], []
    for k, z in more.items():                               # the tables come before the pictures
        index.append(struct.pack("<8s3Q", k.encode(), at, len(z), len(tables[k])))
        body.append(z)
        at += len(z)
    list_ = []
    for c, z in zip(chunks, packed):
        list_.append(struct.pack("<4I2Q", c[1], c[2], c[3], c[4], at, len(z)))
        body.append(z)
        at += len(z)
    with open(a.out + ".new", "wb") as f:
        f.write(b"WW2GLOB1" + struct.pack("<3I", len(head), len(chunks), len(more)) + b"".join(head) + b"".join(list_) + b"".join(index) + b"".join(body))
    os.replace(a.out + ".new", a.out)
    by = {}
    for c, z in zip(chunks, packed):
        by[order[c[1]]] = by.get(order[c[1]], 0) + len(z)
    say(a.out, f"{at / 1e6:.1f} MB:", ", ".join(f"{k} {v / 1e6:.1f}" for k, v in list(by.items()) + [(k, len(v)) for k, v in more.items()]))


if __name__ == "__main__":
    main()
