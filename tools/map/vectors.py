#!/usr/bin/env python3
"""Build the line and name data: 1939 borders and ownership, rivers, rail, places, country labels.

    vectors.py --src DIR --out FILE

Railways under the ODbL or CC BY-SA go to rail-odbl.lin and rail-bysa.lin beside it ("WW2LIN1\\0", then lines as below).

Layout (little endian): "WW2VEC1\\0", then
  countries  u32 n, n x {u8 id, u8 r, g, b, f32 x, y, reach, str name}
  places     u32 n, n x {f32 x, y, u32 people, u8 rank, u8 capital, u8 owner, str name}
  lines      u32 n, n x {u8 kind, u8 rank, u32 points, points x {i32 x, y in decimetres}}
  owner      u32 side, u32 size, zstd bytes: country id per cell, row 0 south; 0 sea or unowned, 255 off the map
"""
import argparse, io, json, math, os, struct, time, unicodedata, zipfile
from concurrent.futures import ProcessPoolExecutor
import numpy as np
import zstandard
from scipy import ndimage as nd
from osgeo import gdal, ogr, osr
from pyproj import CRS, Transformer
from shapely import wkb, prepared
from shapely.geometry import LineString, MultiLineString, Polygon, Point, box, mapping, shape
from shapely.ops import linemerge, polygonize, transform, unary_union
from shapely.strtree import STRtree

gdal.UseExceptions(), ogr.UseExceptions()
ROOT, X0, Y0 = 8192000.0, -4096000.0, -3686400.0
PROJ = CRS.from_proj4("+proj=laea +lat_0=52 +lon_0=20 +datum=WGS84 +units=m +no_defs")
FWD = Transformer.from_crs(4326, PROJ, always_xy=True)
SIDE = 8192
BORDER, RIVER, RAIL, ROAD, COAST = range(5)
DATE = "1939-09-01"
WINDOW = box(-32, 28, 72, 75)
HERE = os.path.dirname(os.path.abspath(__file__))

# English name on the source's relation -> (short name on the map, colour, language of its place names)
COUNTRIES = {
    "German Reich": ("Germany", (96, 104, 92), "de"), "Poland": ("Poland", (190, 92, 88), "pl"),
    "Soviet Union": ("Soviet Union", (160, 62, 48), "ru"), "French Republic": ("France", (74, 104, 168), "fr"),
    "United Kingdom": ("United Kingdom", (186, 122, 92), "en"), "Italy": ("Italy", (98, 138, 86), "it"),
    "Slovak Republic": ("Slovakia", (120, 128, 160), None), "Free City of Danzig": ("Danzig", (150, 120, 60), "de"),
    "Ireland": ("Ireland", (86, 150, 96), "en"), "Kingdom of Romania": ("Romania", (200, 170, 84), None),
    "Latvia": ("Latvia", (150, 84, 96), None), "Estonia": ("Estonia", (92, 134, 164), None),
    "Lithuania": ("Lithuania", (176, 160, 80), None), "Finland": ("Finland", (176, 192, 210), None),
    "Sweden": ("Sweden", (98, 140, 178), "sv"), "Norway": ("Norway", (150, 110, 110), None),
    "Denmark": ("Denmark", (188, 110, 100), None), "Kingdom of the Netherlands": ("Netherlands", (214, 140, 70), "nl"),
    "Belgium": ("Belgium", (196, 164, 76), None), "Luxembourg": ("Luxembourg", (130, 160, 180), None),
    "Switzerland": ("Switzerland", (190, 100, 90), None), "Kingdom of Hungary": ("Hungary", (120, 150, 104), "hu"),
    "Kingdom of Yugoslavia": ("Yugoslavia", (104, 124, 170), None), "Tsardom of Bulgaria": ("Bulgaria", (134, 158, 110), None),
    "Greece": ("Greece", (110, 158, 196), None), "Turkey": ("Turkey", (176, 130, 104), "tr"),
    "Italian protectorate of Albania": ("Albania", (150, 100, 90), None), "Spain": ("Spain", (206, 164, 88), "es"),
    "Portugal": ("Portugal", (112, 146, 96), "pt"), "Kingdom of Iceland": ("Iceland", (150, 170, 190), None),
    "Italian Libya": ("Libya", (98, 138, 86), "it"), "French protectorate of Tunisia": ("Tunisia", (74, 104, 168), "fr"),
    "French protectorate in Morocco": ("French Morocco", (74, 104, 168), "fr"), "Iran": ("Iran", (150, 160, 120), None),
    "Hashemite Kingdom of Iraq": ("Iraq", (180, 150, 110), None), "Syrian Republic": ("Syria", (90, 116, 170), "fr"),
    "Lebanese Republic": ("Lebanon", (90, 116, 170), "fr"), "British Cyprus": ("Cyprus", (186, 122, 92), "en"),
    "Crown Colony of Malta": ("Malta", (186, 122, 92), "en"), "Gibraltar": ("Gibraltar", (186, 122, 92), "en"),
    "Tangier International Zone": ("Tangier", (170, 170, 170), None), "Isle of Man": ("Isle of Man", (186, 122, 92), "en"),
    "Italian Islands of the Aegean": ("Dodecanese", (98, 138, 86), "it"), "Andorra": ("Andorra", (170, 150, 90), None),
    "Liechtenstein": ("Liechtenstein", (120, 110, 160), None), "Monaco": ("Monaco", (190, 110, 110), None),
    "San Marino": ("San Marino", (130, 160, 190), None), "Vatican City": ("Vatican City", (210, 200, 120), None),
    "Kingdom of Egypt": ("Egypt", (170, 160, 100), "en"), "Palestine Mandate": ("Palestine", (186, 122, 92), "en"),
    "Emirate of Transjordan": ("Transjordan", (186, 122, 92), "en"), "Saudi Arabia": ("Saudi Arabia", (120, 150, 100), None),
    "Protectorate of Kuwait": ("Kuwait", (186, 122, 92), "en"),
    "Guernsey": ("Guernsey", (186, 122, 92), "en"), "Jersey": ("Jersey", (186, 122, 92), "en"),
}


RU = dict(zip("абвгдеёзийклмнопрстуфыэ", "a b v g d e yo z i y k l m n o p r s t u f y e".split()))
RU.update({"ж": "zh", "х": "kh", "ц": "ts", "ч": "ch", "ш": "sh", "щ": "shch", "ъ": "", "ь": "", "ю": "yu", "я": "ya"})


def latin(s):
    """Russian name in Latin letters, the way English maps of the time spelled it."""
    if not s:
        return s
    out = "".join(RU.get(c, RU[c.lower()].capitalize() if c.lower() in RU else c) for c in s)
    for a, b in (("iy ", "y "), ("yy ", "y ")):
        out = (out + " ").replace(a, b).strip()
    return out


def alive(t):
    return t.get("start_date", "0000") <= DATE and (t.get("end_date", "9999") + "-99-99")[:10] >= DATE


def to_map(g):
    return transform(FWD.transform, g)


def shapes(src, name, columns=()):
    """Natural Earth layer as [(geometry in degrees, {column: value})], cut to the window."""
    v = ogr.Open(f"/vsizip/{src}/vectors/{name}.zip/{name}.shp")
    lay = v.GetLayer()
    lay.SetSpatialFilterRect(*WINDOW.bounds)
    out = []
    for f in lay:
        g = f.GetGeometryRef()
        if g is not None:
            out.append((wkb.loads(bytes(g.ExportToWkb())), {c: f.GetField(c) for c in columns}))
    return out


def rasterize(pairs, side=SIDE, touched=False):
    """Burn (geometry on the map, value) into a grid of the whole map; row 0 is the south edge."""
    ds = gdal.GetDriverByName("MEM").Create("", side, side, 1, gdal.GDT_Byte)
    r = ROOT / side
    ds.SetGeoTransform((X0, r, 0, Y0 + ROOT, 0, -r))
    srs = osr.SpatialReference()
    srs.ImportFromWkt(PROJ.to_wkt())
    ds.SetProjection(srs.ExportToWkt())
    v = ogr.GetDriverByName("MEM").CreateDataSource("m")
    lay = v.CreateLayer("m", srs, ogr.wkbUnknown)
    lay.CreateField(ogr.FieldDefn("v", ogr.OFTInteger))
    for g, val in pairs:
        o = ogr.Feature(lay.GetLayerDefn())
        o.SetField("v", int(val))
        o.SetGeometry(ogr.CreateGeometryFromWkb(g.wkb))
        lay.CreateFeature(o)
    gdal.RasterizeLayer(ds, [1], lay, options=["ATTRIBUTE=v"] + (["ALL_TOUCHED=TRUE"] if touched else []))
    return ds.ReadAsArray()[::-1].copy()


def lines_of(g):
    if g.is_empty:
        return []
    if g.geom_type == "LineString":
        return [g]
    return [p for q in getattr(g, "geoms", []) for p in lines_of(q)]


def outline(e):
    """One country's area in degrees, from its relation, cut to the window."""
    lines, inner = [], []
    for m in e["members"]:
        if m["type"] == "way" and m.get("role") not in ("label", "admin_centre"):
            pts = [(p["lon"], p["lat"]) for p in m["geometry"] if p]
            if len(pts) > 1:
                (inner if m.get("role") == "inner" else lines).append(LineString(pts))
    area = unary_union(list(polygonize(unary_union(lines))))
    if inner:
        area = area.difference(unary_union(list(polygonize(unary_union(inner)))))
    return area.buffer(0).intersection(WINDOW)


def mend_borders(els, path="data/map/borders_1939.tsv"):
    """Corrections by hand: a stretch of a border way replaced, in every country that has the way."""
    rows = [l.rstrip("\n").split("\t") for l in open(path, encoding="utf-8") if l.strip() and l[0] != "#"][1:]
    for way, name, points, _ in rows:
        new = [tuple(map(float, p.split())) for p in points.split(";")]
        done = 0
        for e in els:
            for m in e["members"]:
                if m["type"] != "way" or m["ref"] != int(way):
                    continue
                g = [p for p in m["geometry"] if p]
                a, b = (min(range(len(g)), key=lambda i: math.hypot((g[i]["lon"] - q[0]) * math.cos(math.radians(q[1])), g[i]["lat"] - q[1]))
                        for q in (new[0], new[-1]))
                assert a < b, f"{name}: points against the direction of way {way}"
                m["geometry"] = g[:a] + [{"lon": lo, "lat": la} for lo, la in new] + g[b + 1:]
                done += 1
        assert done, f"{name}: no way {way}"
        print(f"  border corrected: {name} ({done} outlines)")


def countries(src, ex):
    els, ways, seen = json.load(open(src + "/vectors/ohm_countries.json"))["elements"], [], set()
    mend_borders(els)
    use = []
    for e in els:
        info = COUNTRIES.get(e["tags"].get("name:en", e["tags"].get("name")))
        if not info:
            print("  not used:", e["tags"].get("name:en", e["tags"].get("name")))
            continue
        use.append((info, e))
        for m in e["members"]:
            if m["type"] == "way" and m["ref"] not in seen and m.get("role") not in ("label", "admin_centre"):
                seen.add(m["ref"])
                pts = [(p["lon"], p["lat"]) for p in m["geometry"] if p]
                if len(pts) > 1:
                    ways.append(LineString(pts))
    out = []
    for (info, _), area in zip(use, ex.map(outline, [e for _, e in use])):
        if area.is_empty:
            print("  no area:", info[0])
        else:
            out.append((info, area))
    return out, ways


def pack(kind, rank, g, tol):
    out = []
    for l in lines_of(g):
        q = np.asarray(l.simplify(tol).coords)[:, :2]
        if len(q) > 1:
            out.append((kind, rank, np.rint(q * 10).astype("<i4")))
    return out


def rivers(src):
    out = []
    for name in ("ne_10m_rivers_lake_centerlines", "ne_10m_rivers_europe"):
        for g, f in shapes(src, name, ("scalerank", "featurecla")):
            if "River" in (f["featurecla"] or "") or "Canal" in (f["featurecla"] or ""):
                out += pack(RIVER, int(f["scalerank"] or 9), to_map(g.intersection(WINDOW).segmentize(0.05)), 60)
    return out


def terms(t):
    """Which file a railway goes to: 0 free or credit only, 1 ODbL, 2 CC BY-SA. The last two want the data shared alike."""
    s = " ".join(str(t.get(k, "")) for k in ("license", "licence", "source:license")).upper()
    return 2 if "SA" in s.replace("-", " ").split() else 1 if "ODBL" in s else 0


def rail_strip(path):
    out = []
    for e in json.load(open(path))["elements"]:
        if alive(e["tags"]) and not e["tags"].get("service"):
            pts = [(q["lon"], q["lat"]) for q in e["geometry"] if q]
            if len(pts) > 1:
                g = to_map(LineString(pts))
                out.append((e["id"], terms(e["tags"]), g.length, pack(RAIL, int(e["tags"].get("railway") == "narrow_gauge"), g, 3)))
    return out


LANGS = ["de", "pl", "fr", "en", "it", "sv", "nl", "hu", "tr", "es", "pt", "ru"]


def town_names(src):
    """GeoNames towns inside the map: {id: (name, ascii, lon, lat, people)} and {id: {language: name}}."""
    towns, other, want = {}, {}, {l.encode() for l in LANGS + ["cs", "sk", "lt"]}
    with zipfile.ZipFile(f"{src}/vectors/cities1000.zip") as z:
        for row in io.TextIOWrapper(z.open("cities1000.txt"), "utf-8"):
            c = row.rstrip("\n").split("\t")
            la, lo = float(c[4]), float(c[5])
            if 34 < la < 72 and -25 < lo < 60 and c[7] not in ("PPLX", "PPLH", "PPLQ", "PPLW"):
                towns[c[0].encode()] = (c[1], c[2], lo, la, int(c[14] or 0))
    with zipfile.ZipFile(f"{src}/vectors/alternateNamesV2.zip") as z:
        for row in z.open("alternateNamesV2.txt"):
            c = row.split(b"\t", 7)
            if c[2] in want and c[1] in towns and c[5] != b"1" and c[6] != b"1":
                d = other.setdefault(c[1], {})
                l = c[2].decode()
                if l not in d or c[4] == b"1":
                    d[l] = c[3].decode()
    return towns, other


def names_1939():
    """names_1939.tsv: {GeoNames id: (name or None = leave it off the map, people of 1939 or None)}."""
    out = {}
    with open(HERE + "/names_1939.tsv", encoding="utf-8") as f:
        rows = [l.rstrip("\n").split("\t") for l in f if l[0] != "#"]
    for r in rows[1:]:
        out[r[0].encode()] = (r[2] or None, int(r[6]) if r[6] else None)
    return out


def same(s):
    """A name for comparing: no accents, no case, no signs."""
    return "".join(c for c in unicodedata.normalize("NFD", (s or "").lower().replace("ł", "l")) if c.isalnum())


def label_spot(m):
    d = nd.distance_transform_edt(m)
    yy, xx = np.unravel_index(np.argmax(nd.gaussian_filter(d, 6) * (d > 0)), d.shape)
    return float(xx), float(yy), float(d.max())


def text(s):
    b = s.encode()
    return struct.pack("<H", len(b)) + b


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--src", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--areas", help="europe.areas: write names-1936.tsv too")
    p.add_argument("--towns", help="towns39.tsv from towns.py: people in 1939 instead of today")
    a = p.parse_args()
    src = a.src
    then = {}
    if a.towns:
        for l in list(open(a.towns, encoding="utf-8"))[1:]:
            lo, la, n39 = map(float, l.split("\t")[:3])
            then.setdefault((math.floor(lo * 10), math.floor(la * 10)), []).append((lo, la, int(n39)))

    def people39(lo, la, now):
        """The town within 4 km with the most people then."""
        near = [t for i in (-1, 0, 1) for j in (-1, 0, 1) for t in then.get((math.floor(lo * 10) + i, math.floor(la * 10) + j), ()) if math.hypot((t[0] - lo) * math.cos(math.radians(la)), t[1] - la) < 0.036]
        return max((t[2] for t in near), default=now if not a.towns else round(now * 0.5))

    def later(lo, la):
        """Founded after the war: the nearest town within 1.5 km had nobody then."""
        near = [(math.hypot((t[0] - lo) * math.cos(math.radians(la)), t[1] - la), t[2]) for i in (-1, 0, 1) for j in (-1, 0, 1) for t in then.get((math.floor(lo * 10) + i, math.floor(la * 10) + j), ())]
        return bool(near) and min(near)[0] < 0.0135 and min(near)[1] == 0

    t0 = time.time()
    step = lambda what: print("[%5.1f s] %s" % (time.time() - t0, what), flush=True)
    ex = ProcessPoolExecutor(8)
    names_job, rivers_job = ex.submit(town_names, src), ex.submit(rivers, src)
    rail_jobs = [ex.submit(rail_strip, f"{src}/vectors/ohm_rail_{lo}.json") for lo in range(-25, 60, 5)]
    land_deg = unary_union([g.buffer(0) for g, _ in shapes(src, "ne_10m_land")]).intersection(WINDOW)
    land = rasterize([(to_map(land_deg), 1)], touched=True)
    step('land')
    cs, ways = countries(src, ex)
    step('outlines')
    cs.sort(key=lambda c: -c[1].area)                       # small countries are drawn over large ones
    ids = {c[0][0]: i + 1 for i, c in enumerate(cs)}
    areas = [to_map(c[1]) for c in cs]
    raw = rasterize([(g, i + 1) for i, g in enumerate(areas)])
    owner = np.where(land > 0, raw, 0).astype(np.uint8)
    print("countries", len(cs), " land without an owner: %.2f %%" % (100 * ((land > 0) & (raw == 0)).sum() / (land > 0).sum()))

    # Off the map: outside the part with terrain.
    r = ROOT / SIDE
    back = Transformer.from_crs(PROJ, 4326, always_xy=True)
    k = np.arange(0, SIDE + 8, 8)
    lon, lat = back.transform(*np.meshgrid(X0 + (k + 0.5) * r, Y0 + (k + 0.5) * r))
    at = np.arange(SIDE) / 8
    lon, lat = (nd.map_coordinates(v, np.meshgrid(at, at, indexing="ij"), order=1, output=np.float32) for v in (lon, lat))
    owner[~((lon > -25) & (lon < 60) & (lat > 34) & (lat < 72))] = 255

    # Borders: a boundary line with a different country on each side. (The rest is coast or sea limits.)
    cell = lambda x, y: owner[min(max(int((y - Y0) / r), 0), SIDE - 1), min(max(int((x - X0) / r), 0), SIDE - 1)]
    lines = []

    keep = []
    for w in ways:
        if not w.intersects(WINDOW):
            continue
        m = to_map(w.segmentize(0.03))
        q = np.asarray(m.coords)
        run = [q[0]]
        for s, e in zip(q[:-1], q[1:]):
            d = e - s
            n = np.hypot(*d)
            if n == 0:
                continue
            nx, ny, mid = -d[1] / n, d[0] / n, (s + e) / 2
            ok = False
            for off_m in (600, 1500, 3500):             # the near one for salients narrower than the others
                A, B = cell(mid[0] + nx * off_m, mid[1] + ny * off_m), cell(mid[0] - nx * off_m, mid[1] - ny * off_m)
                ok |= A != B and A not in (0, 255) and B not in (0, 255)
            if ok:
                run.append(e)
            else:
                if len(run) > 1:
                    keep.append(LineString(run))
                run = [e]
        if len(run) > 1:
            keep.append(LineString(run))
    merged = linemerge(unary_union(keep))
    lines += pack(BORDER, 0, merged, 15)
    step('borders')
    print("borders", len(lines), "lines, %.0f km" % (merged.length / 1000))

    lines += rivers_job.result()
    seen, km, shared = set(), [0, 0, 0], [lines, [], []]
    for j in rail_jobs:
        for k, t, length, packed in j.result():
            if k not in seen:                               # strips overlap: a line is in every strip it touches
                seen.add(k)
                km[t] += length / 1000
                shared[t] += packed
    print("rail: %.0f km free, %.0f km ODbL, %.0f km CC BY-SA" % tuple(km))
    for name, ls in (("rail-odbl.lin", shared[1]), ("rail-bysa.lin", shared[2])):
        with open(os.path.join(os.path.dirname(a.out), name), "wb") as o:
            o.write(struct.pack("<8sI", b"WW2LIN1\0", len(ls)))
            for kind, rank, q in ls:
                o.write(struct.pack("<BBI", kind, min(rank, 255), len(q)) + q.tobytes())
    step('rail')

    # Places. The name is the one in the language of the 1939 owner.
    # First names_1939.tsv (by GeoNames id, so two towns of one name stay apart), then names_1939.json (by modern name).
    fix = json.load(open(HERE + "/names_1939.json"))["names"]
    by_id = names_1939()
    lang = {ids[c[0][0]]: c[0][2] for c in cs}
    short = {ids[c[0][0]]: c[0][0] for c in cs}
    places, used = [], []
    earlier = []                                            # number of a place, its name before the land changed hands
    areas, first = None, {}
    if a.areas:                                             # made by areas.py from an earlier run of this program: the borders of 1939 do not depend on it
        b = open(a.areas, "rb").read()
        areas = np.frombuffer(zstandard.decompress(b[16:16 + struct.unpack("<I", b[12:16])[0]]), np.uint8).reshape(SIDE, SIDE)
        rows = [l.rstrip("\n").split("\t") for l in open("data/map/areas.tsv", encoding="utf-8") if l[0] != "#"]
        first = {int(q[0]): q[2] for q in rows[1:] if q[2] != q[-1]}

    def before(x, y, k, local, now):
        """The name in the language of the state that had the place on 1 January 1936."""
        if areas is None:
            return
        was = first.get(int(areas[min(max(int((y - Y0) / r), 0), SIDE - 1), min(max(int((x - X0) / r), 0), SIDE - 1)]))
        if was in ("Czechoslovakia", "Lithuania"):
            by = other.get(k, {})
            n = (by.get("cs") or by.get("sk") if short.get(now) in ("Germany", "Poland") else local or by.get("sk")) if was == "Czechoslovakia" else by.get("lt")
            n = n or local
            if n and n != places[-1][6]:
                earlier.append((len(places) - 1, n))

    def near(x, y, reach=4500):
        return any(abs(x - u) < reach and abs(y - v) < reach for u, v in used)

    def name39(modern, own, by_lang, local):
        modern = " ".join(modern.split())
        if modern in fix:
            n = fix[modern]
            if n is None:
                return None
            if "|" in n:
                de, other = n.split("|")
                n = de if short.get(own) == "Germany" else other
            return n
        n = by_lang.get(lang.get(own))
        return (latin(n) if lang.get(own) == "ru" else n) or local
    langs = LANGS
    towns, other = names_job.result()
    step('names')
    where = {}
    for k, t in towns.items():
        where.setdefault((round(t[2], 1), round(t[3], 1)), []).append(k)

    def around(lo, la):
        return [k for i in (-.1, 0, .1) for j in (-.1, 0, .1) for k in where.get((round(lo + i, 1), round(la + j, 1)), [])]

    def geonames_id(f, lo, la):
        """The GeoNames row of a Natural Earth town: the same name close by, else a near and large one within 6 km."""
        want = {same(f[c]) for c in ("NAME", "NAMEASCII", "NAME_EN")}
        far = lambda k: math.hypot((towns[k][2] - lo) * math.cos(math.radians(la)), towns[k][3] - la) * 111
        near = around(lo, la)
        hit = [k for k in near if same(towns[k][0]) in want or same(towns[k][1]) in want]
        if hit:
            return max(hit, key=lambda k: towns[k][4])
        hit = [k for k in near if far(k) < 6 and towns[k][4] > 0.2 * (f["POP_MAX"] or 0)]
        return min(hit, key=lambda k: far(k) - 1.5 * math.log10(towns[k][4] + 1)) if hit else None

    def geonames_near(lo, la, pop):
        """The largest GeoNames town within a few km: its names cover the old German ones better."""
        best = around(lo, la)
        best = [k for k in best if abs(towns[k][2] - lo) < 0.09 and abs(towns[k][3] - la) < 0.06]
        return other.get(max(best, key=lambda k: towns[k][4]), {}) if best else {}

    def rank_of(pop):
        k = 0.5 if a.towns else 1                           # towns were smaller: the same number of names at each height
        return 9 if pop >= 50000 * k else 10 if pop >= 20000 * k else 11 if pop >= 8000 * k else 12 if pop >= 3000 * k else 13

    taken = set()                                           # GeoNames towns that Natural Earth already gave
    cols = ["NAME", "NAMEASCII", "NAME_EN", "SCALERANK", "POP_MAX", "FEATURECLA", "ADM0CAP"] + ["NAME_" + l.upper() for l in langs]
    for g, f in sorted(shapes(src, "ne_10m_populated_places", cols), key=lambda t: (t[1]["SCALERANK"], -t[1]["POP_MAX"])):
        x, y = FWD.transform(g.x, g.y)
        own = int(cell(x, y))
        if own == 255:
            continue
        if own == 0:                                        # on the shore: take the nearest owner
            for d in (2000, 4000, 7000):
                near_ids = [cell(x + i * d, y + j * d) for i in (-1, 0, 1) for j in (-1, 0, 1)]
                near_ids = [int(v) for v in near_ids if v not in (0, 255)]
                if near_ids:
                    own = max(set(near_ids), key=near_ids.count)
                    break
        by = {l: f["NAME_" + l.upper()] for l in langs}
        if by["de"] in (None, "", f["NAME"], by["pl"], by["ru"]):   # no German name of its own: GeoNames may know one
            by["de"] = geonames_near(g.x, g.y, f["POP_MAX"]).get("de") or by["de"]
        k = geonames_id(f, g.x, g.y)
        n, people = by_id[k] if k in by_id else (name39(f["NAME"], own, by, f["NAME"]), None)
        if k is not None:
            taken.add(k)
        if n is None or later(g.x, g.y):
            continue
        rank = int(f["SCALERANK"]) if people is None else max(int(f["SCALERANK"]), rank_of(people))
        places.append([x, y, people39(g.x, g.y, int(f["POP_MAX"] or 0)) if people is None else people, rank, 0, own, n])
        before(x, y, k, towns[k][0] if k in towns else f["NAME"], own)
        used.append((x, y))
    CAPITALS = {"Berlin", "Warszawa", "Moscow", "Paris", "London", "Roma", "Bratislava", "Danzig", "Dublin", "București", "Bucharest", "Riga",
                "Tallinn", "Kaunas", "Helsinki", "Stockholm", "Oslo", "Copenhagen", "København", "Amsterdam", "Brussels", "Luxembourg", "Bern",
                "Budapest", "Belgrade", "Sofia", "Athens", "Ankara", "Tirana", "Madrid", "Lisboa", "Reykjavík", "Reykjavik", "Tehran"}
    for q in places:
        q[4] = q[6] in CAPITALS

    if towns:
        grid = {}
        for u, v in used:
            grid.setdefault((int(u // 5000), int(v // 5000)), []).append((u, v))
        added = 0
        order = sorted(towns.items(), key=lambda t: -t[1][4])
        xs, ys = FWD.transform([t[2] for _, t in order], [t[3] for _, t in order])
        for (k, (n, asc, lo, la, pop)), x, y in zip(order, xs, ys):
            if k in taken:
                continue
            cx, cy = int(x // 5000), int(y // 5000)
            reach = 5000 if pop > 20000 else 2000
            if any(abs(u - x) < reach and abs(v - y) < reach for i in (-1, 0, 1) for j in (-1, 0, 1)
                   for u, v in grid.get((cx + i, cy + j), [])):
                continue
            own = int(cell(x, y))
            if own in (0, 255):
                own = next((int(v) for d in (1500, 3000) for i in (-1, 1) for j in (-1, 1)
                            if (v := cell(x + i * d, y + j * d)) not in (0, 255)), 0)
                if not own:
                    continue
            nm, people = by_id[k] if k in by_id else (name39(n, own, other.get(k, {}), n), None)
            if nm is None or later(lo, la):
                continue
            pop = people39(lo, la, pop) if people is None else people
            rank = rank_of(pop)
            places.append([x, y, pop, rank, 0, own, nm])
            before(x, y, k, n, own)
            grid.setdefault((cx, cy), []).append((x, y))
            added += 1
        print("towns", added)
    else:
        print("  no GeoNames yet")
    print("places", len(places), " with another name in 1936:", len(earlier), earlier[:0] or [(places[i][6], n) for i, n in earlier[:12]])
    if a.areas:
        with open(os.path.join(os.path.dirname(a.out), "names-1936.tsv"), "w", encoding="utf-8") as o:
            o.write("# Names of places on land that changed hands, as the state wrote them that had it on 1 January 1936. By vectors.py, for the europe.vec beside it.\n")
            o.writelines(f"{i}\t{places[i][6]}\t{n}\n" for i, n in earlier)
    for want in ("Kłobuck", "Częstochowa", "Breslau", "Danzig", "Wilno", "Stalingrad", "Königsberg", "Prag"):
        hit = [q for q in places if q[6] == want]
        print("  ", want, [(round(q[0]), round(q[1]), short.get(q[5])) for q in hit][:2])

    # Country labels: the middle of the widest part of the main landmass, inside the map.
    grid4 = owner[::4, ::4]
    step("places")
    out = [struct.pack("<8sI", b"WW2VEC1\0", len(cs))]
    spots = ex.map(label_spot, [np.pad(grid4 == i + 1, 1) for i in range(len(cs))])
    for i, ((info, _), (xx, yy, reach)) in enumerate(zip(cs, spots)):
        out.append(struct.pack("<BBBBfff", i + 1, *info[1], X0 + (xx - 0.5) * 4 * r, Y0 + (yy - 0.5) * 4 * r,
                               reach * 4 * r) + text(info[0]))
    out.append(struct.pack("<I", len(places)))
    for x, y, pop, rank, cap, own, n in places:
        out.append(struct.pack("<ffIBBB", x, y, pop, rank, cap, own) + text(n))
    out.append(struct.pack("<I", len(lines)))
    for kind, rank, q in lines:
        out.append(struct.pack("<BBI", kind, min(rank, 255), len(q)) + q.tobytes())
    z = zstandard.compress(owner.tobytes(), 12)
    out.append(struct.pack("<II", SIDE, len(z)) + z)
    with open(a.out + ".part", "wb") as o:
        o.write(b"".join(out))
    os.replace(a.out + ".part", a.out)
    print(a.out, "%.1f MB" % (os.path.getsize(a.out) / 1e6))


if __name__ == "__main__":
    main()
