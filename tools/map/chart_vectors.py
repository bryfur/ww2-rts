#!/usr/bin/env python3
"""Whose land it is, towns, rivers and railways of a further chart (chart.py):

    chart_vectors.py asia --src SRC --chart-src C --globe world.globe --out FOLDER [--areas] [--lines] [--talk]

SRC as fetch.py leaves it (vectors/); C: ohm_rail_*.json (OpenHistoricalMap's railways with their dates, by strips of 8 degrees). In the container, four minutes. All little endian, all in the chart's metres.

asia.areas   "WW2AREA2", u64 checksum of the globe's list of areas (FNV-1a over the bytes of its table `areas`: another world.globe wants another file), u32 side (8,192), u32 bytes, zstd of side x side u16,
             row 0 south, each less its left neighbour: which area of world.globe a kilometre belongs to (0 sea; the land's areas go on three kilometres over the water, so that shores have an owner);
             u32 n, n x {u16 area, u16 the other, u32 points, points x {i32 x, y in decimetres}}: the lines between areas
asia.vec     "WW2VEC2", u32 n, n x {f32 x, y, u32 people about 1937, u8 rank, u8 bits (1 capital, 2 port), u16 area, str name of 1936, str name of today where another};
             u32 n, n x {u8 kind (1 river, 2 railway), u8 rank (railway: 1 narrow), u16 gauge in mm, i32 first day, i32 the day after the last (days since 1 January 1936), str name, u32 points, points x {i32 x, y}}
asia.land    tints, fields, needles (land.py's form), with --look
asia.depth   how deep the sea is, with --depth
asia-odbl.vec, asia-bysa.vec   the same with no towns: railways whose terms ask for sharing alike"""
import argparse, collections, datetime, io, json, math, os, re, struct
import fiona, numpy as np, zstandard
from pyproj import Transformer
from rasterio import features
from rasterio.transform import from_origin
from scipy import ndimage as nd
from shapely import STRtree
from shapely.geometry import LineString, Point, Polygon, shape
from shapely.ops import linemerge, transform
import build as B, chart
from chart_past import BOX, GUESS

HERE = os.path.dirname(os.path.abspath(__file__)) + "/../../"
SIDE = 8192
RIVER, RAIL = 1, 2
EVER, NEVER = -(1 << 31), (1 << 31) - 1
text = lambda s: struct.pack("<H", len(s.encode())) + s.encode()


def table(name):
    rows = [l.rstrip("\n").split("\t") for l in open(HERE + "data/world/" + name, encoding="utf-8") if l[0] != "#" and l.strip()]
    return [dict(zip(rows[0], r + [""] * len(rows[0]))) for r in rows[1:]]


def polygons(path):
    with fiona.open("zip://" + path) as f:
        for q in f:
            if q["geometry"]:
                yield shape(q["geometry"]), {k.lower(): v for k, v in q["properties"].items()}


def globe_areas(path):
    """The table `areas` of world.globe: its rows, and the checksum the game reckons too."""
    b = open(path, "rb").read(1 << 24)
    assert b[:8] == b"WW2GLOB1"
    images, chunks, tables = struct.unpack_from("<3I", b, 8)
    for i in range(tables):
        name, at, n, whole = struct.unpack_from("<8s3Q", b, 20 + 28 * images + 32 * chunks + 32 * i)
        if name.rstrip(b"\0") == b"areas":
            t = zstandard.decompress(b[at:at + n], whole)
            s = 0xcbf29ce484222325
            for c in t:
                s = (s ^ c) * 0x100000001b3 & 0xffffffffffffffff
            return [tuple(l.split("\t")) for l in t.decode().rstrip("\n").split("\n")], s
    raise SystemExit("no areas in " + path)


def areas(a, fwd):
    rows, checksum = globe_areas(a.globe)
    index = {(r[0], tuple(r[1:])): i + 1 for i, r in enumerate(rows)}
    known = {r[0] for r in rows}
    w, s, e, n = BOX[a.chart]
    grid_of = lambda shapes, dtype="uint16", touched=False: features.rasterize(shapes, (SIDE, SIDE), transform=from_origin(B.X0, B.Y0 + B.ROOT, 1000, 1000), all_touched=touched, dtype=dtype)[::-1]
    units, codes = [], [None]
    for g, p in polygons(a.src + "/vectors/ne_10m_admin_1_states_provinces.zip"):
        if p["adm1_code"] in known and g.bounds[0] < e + 5 and g.bounds[2] > w - 5 and g.bounds[1] < n + 5 and g.bounds[3] > s - 5:
            codes.append(p["adm1_code"])
            units.append((transform(fwd.transform, g.segmentize(0.25)), len(codes) - 1, g.area))
    units.sort(key=lambda q: -q[2])
    great = grid_of([(g, k) for g, k, m in units if m >= 0.02])
    small = grid_of([(g, k) for g, k, m in units if m < 0.02], touched=True) if any(m < 0.02 for *_, m in units) else np.zeros_like(great)
    grid = np.where(great, great, small)
    what, number = [(None, ())] + [(c, ()) for c in codes[1:]], {(c, ()): i + 1 for i, c in enumerate(codes[1:])}
    back = Transformer.from_crs(B.PROJ, 4326, always_xy=True)
    for c in table("cuts.tsv"):
        pts = [tuple(float(v) for v in p.split()) for p in c["points"].split(";")]
        g = Polygon(pts).buffer(0) if c["form"] == "area" else LineString(pts).buffer(float(c["width_km"]) / 111)
        if g.bounds[2] < w or g.bounds[0] > e or g.bounds[1] > n:
            continue
        m = grid_of([(transform(fwd.transform, g.segmentize(0.1)), 1)], "uint8") > 0
        for k in np.unique(grid[m]):
            if k and any(u == what[k][0] or u[-1] == "*" and what[k][0].startswith(u[:-1]) for u in c["adm1"].split(";")):
                new = (what[k][0], what[k][1] + (c["id"],))
                if new not in number:
                    number[new] = len(what)
                    what.append(new)
                grid[m & (grid == k)] = number[new]
    # The numbers of the globe. A piece so small that the globe's squares have none like it goes to the nearest thing: the same unit with as many of the same cuts as there are.
    to, odd = np.zeros(len(what), np.uint16), 0
    for i, (u, cuts) in enumerate(what[1:], 1):
        if (u, cuts) not in index:
            n_ = int((grid == i).sum())
            odd += n_
        k = cuts
        while (u, k) not in index and k:
            k = k[:-1]
        to[i] = index.get((u, k)) or next(v for (q, _), v in index.items() if q == u)
    grid = to[grid]
    d, ij = nd.distance_transform_edt(grid == 0, return_indices=True)
    grid = np.where(d <= 3, grid[ij[0], ij[1]], 0).astype("<u2")
    print(len(units), "units,", len(np.unique(grid)) - 1, "areas,", odd, "km2 in pieces the globe does not know")
    lines = borders(grid)
    d = grid.copy()
    d[:, 1:] = grid[:, 1:] - grid[:, :-1]
    z = zstandard.compress(d.tobytes(), 17)
    f = f"{a.out}/{a.chart}.areas"
    open(f + ".new", "wb").write(b"WW2AREA2" + struct.pack("<QII", checksum, SIDE, len(z)) + z + struct.pack("<I", len(lines)) + b"".join(lines))
    os.replace(f + ".new", f)
    np.save(a.out + "/../areas.npy", grid)
    print(f, os.path.getsize(f), "bytes,", len(lines), "border lines")


def borders(g):
    """As globe.py does it: along the edges of the squares, their steps taken out."""
    g = g.astype(np.int64)
    segs = []
    for A, C, along in ((g[:, :-1], g[:, 1:], True), (g[:-1], g[1:], False)):
        j, i = np.nonzero((A != C) & (A > 0) & (C > 0))
        segs.append(np.stack([A[j, i], C[j, i]] + ([i + 1, j, i + 1, j + 1] if along else [i, j + 1, i + 1, j + 1]), 1))
    s = np.concatenate(segs)
    s[:, :2] = np.sort(s[:, :2], 1)
    s = s[np.lexsort((s[:, 1], s[:, 0]))]
    out = []
    for r in np.split(s, np.nonzero(np.any(np.diff(s[:, :2], axis=0) != 0, 1))[0] + 1):
        m = linemerge([LineString([(q[2], q[3]), (q[4], q[5])]) for q in r]) if len(r) > 1 else LineString([(r[0][2], r[0][3]), (r[0][4], r[0][5])])
        for l in getattr(m, "geoms", [m]):
            c = np.asarray(l.coords)
            if len(c) > 2:
                c = np.concatenate([c[:1], (c[1:] + c[:-1]) / 2, c[-1:]])
                for _ in range(3):
                    if len(c) > 5:
                        c[1:-1] = (c[:-2] + 2 * c[1:-1] + c[2:]) / 4
            c = np.asarray(LineString(c).simplify(0.25).coords)
            q = np.rint((np.array([B.X0, B.Y0]) + c * 1000) * 10).astype("<i4")
            out.append(struct.pack("<HHI", int(r[0][0]), int(r[0][1]), len(q)) + q.tobytes())
    return out


# ---- names

INITIALS = {"b": "p", "p": "p", "m": "m", "f": "f", "d": "t", "t": "t", "n": "n", "l": "l", "g": "k", "k": "k", "h": "h", "j": "ch", "q": "ch", "x": "hs", "zh": "ch", "ch": "ch", "sh": "sh", "r": "j", "z": "ts", "c": "ts", "s": "s", "y": "y", "w": "w", "": ""}
FINALS = {"a": "a", "o": "o", "e": "eh", "ai": "ai", "ei": "ei", "ao": "ao", "ou": "ow", "an": "an", "en": "en", "ang": "ang", "eng": "eng", "ong": "ung", "i": "i", "ia": "ia", "ie": "ieh", "iao": "iao", "iu": "iu", "ian": "ien", "in": "in", "iang": "iang", "ing": "ing", "iong": "iung",
          "u": "u", "ua": "wa", "uo": "o", "uai": "wai", "ui": "ui", "uan": "wan", "un": "un", "uang": "wang", "ue": "ueh", "er": "erh", "v": "u"}
WHOLE = {"zhou": "chow", "yan": "yen", "yi": "i", "zi": "tze", "ci": "tze", "si": "sze", "shi": "shih", "zhi": "chih", "chi": "chih", "ri": "jih", "ye": "yeh", "you": "yu", "yong": "yung", "yue": "yueh", "yuan": "yuan", "jie": "kieh", "jiang": "kiang", "jia": "kia", "jin": "kin", "jing": "king",
         "jian": "kien", "jiao": "kiao", "jiu": "kiu", "ji": "tsi", "xi": "si", "xin": "sin", "xing": "hsing", "xiang": "siang", "xian": "hsien", "xiao": "siao", "gui": "kwei", "guang": "kwang", "guan": "kwan", "guo": "kwo", "gua": "kwa", "huang": "hwang", "huai": "hwai", "hua": "hwa", "he": "ho",
         "ge": "ko", "ke": "ko", "de": "teh", "hui": "hwei", "kuan": "kwan", "kui": "kwei", "qing": "tsing", "qian": "tsien", "qi": "chi", "quan": "chuan", "cheng": "cheng", "zuo": "tso", "zhuang": "chwang", "chuan": "chwan", "shui": "shui", "lü": "lu", "ma": "ma"}
SYLLABLE = {i + f for i in INITIALS for f in FINALS} | set(WHOLE)


def post_office(name):
    """Pinyin as the maps of the time might have spelled it: the Chinese Post Office's way by rule, for towns that no table of ours names."""
    s, out = name.lower().replace("'", " ").replace("ü", "u"), []
    for word in s.split():
        while word:
            for k in range(min(6, len(word)), 0, -1):
                rest = word[k:]
                if word[:k] in SYLLABLE and (not rest or rest[0] not in "aeiou") and (not rest or any(rest[:m] in SYLLABLE for m in range(1, 7))):
                    break
            else:
                return name
            y, word = word[:k], word[k:]
            if y in WHOLE:
                out.append(WHOLE[y])
            else:
                i = next(q for q in (y[:2], y[:1], "") if q in INITIALS and y[len(q):] in FINALS)
                out.append(INITIALS[i] + FINALS[y[len(i):]])
    return "".join(out).capitalize()


def dutch(name):
    for x, y in (("J", "Dj"), ("j", "dj"), ("Y", "J"), ("y", "j"), ("C", "Tj"), ("c", "tj"), ("U", "Oe"), ("u", "oe")):
        name = name.replace(x, y)
    return name


def towns(a, fwd, area):
    short = lambda n: n.split(" (")[0].strip()
    w, s, e, n = BOX[a.chart]
    out, taken = [], []
    for r in table("towns.tsv"):
        lon, lat = float(r["lon"]), float(r["lat"])
        x, y = fwd.transform(lon, lat)
        if w < lon < e and s < lat < n and abs(x) < 4.09e6 and B.Y0 < y < B.Y0 + B.ROOT and not (lon < 62.1 and lat > 20 and lat < 34.3):
            out.append((x, y, (int(r["people_1936"]) + int(r["people_1939"])) // 2, r["what"], r["name"], r.get("now", "")))
            taken.append((x, y))
    then = {r["ne_id"]: r for r in table("names.tsv")}
    seen = STRtree([Point(p) for p in taken])
    more = 0
    for g, p in polygons(a.src + "/vectors/ne_10m_populated_places.zip"):
        r = then.get(str(int(p["ne_id"])))
        if not (w < g.x < e and s < g.y < n) or r and r["name_1936"] == "-":
            continue
        x, y = fwd.transform(g.x, g.y)
        if abs(x) > 4.09e6 or len(seen.query(Point(x, y), "dwithin", 9000)):
            continue
        same = [q for q in out if p["name"] in (q[4], q[5]) or r and short(r["name_1936"]) == q[4]]
        if any(math.dist((x, y), q[:2]) < 60000 for q in same):         # the same town a little to one side
            continue
        cc = p["iso_a2"]
        old = short(r["name_1936"]) if r and r["name_1936"] else post_office(p["name"]) if cc == "CN" and p["name"].isascii() and (g.x > 98 and g.y < 45) else dutch(p["name"]) if cc == "ID" else p["name"]
        people = min(int((p["pop_max"] or 0) * GUESS.get(cc, 0.15)), 45000)
        out.append((x, y, people, "", old, p["name"] if p["name"] != old else ""))
        more += 1
    print(len(out), "towns,", more, "of them only from Natural Earth")
    blob = []
    for x, y, people, what, name, now in out:
        size = 1 if people >= 1000000 else 3 if people >= 300000 else 4 if people >= 100000 else 5 if people >= 50000 else 6 if people >= 20000 else 7 if people >= 5000 else 8
        port = "port" in what
        k = area[min(SIDE - 1, max(0, int((y - B.Y0) / 1000))), min(SIDE - 1, max(0, int((x - B.X0) / 1000)))]
        blob.append(struct.pack("<ffIBBH", x, y, people, 6 if port and size > 6 else size, ("capital" in what) | port << 1, int(k)) + text(name) + text(now))
    return blob


# ---- lines

def day(s, last=False):
    """2 forms: 1908 and 1938-06-09. Of a year alone the first day, or with `last` its last."""
    m = re.match(r"(\d{4})(?:-(\d\d))?(?:-(\d\d))?", str(s or ""))
    if not m:
        return NEVER if last else EVER
    y, mo, d = int(m[1]), int(m[2] or (12 if last else 1)), int(m[3] or (28 if last else 1))
    try:
        return (datetime.date(y, max(1, min(12, mo)), max(1, d)) - datetime.date(1936, 1, 1)).days
    except ValueError:
        return (datetime.date(y, 1, 1) - datetime.date(1936, 1, 1)).days


def line(kind, rank, gauge, first, last, name, g, thin):
    out = []
    for q in getattr(g, "geoms", [g]):
        if q.geom_type != "LineString" or q.is_empty:
            continue
        c = np.asarray(q.simplify(thin).coords)[:, :2]
        ok = (np.abs(c[:, 0]) < 4.0955e6) & (c[:, 1] > B.Y0 + 500) & (c[:, 1] < B.Y0 + B.ROOT - 500)
        for run in np.split(np.arange(len(c)), np.nonzero(np.diff(ok.astype(int)))[0] + 1):
            if ok[run[0]] and len(run) > 1:
                p = np.rint(c[run] * 10).astype("<i4")
                out.append(struct.pack("<BBHii", kind, rank, gauge, first, last) + text(name) + struct.pack("<I", len(p)) + p.tobytes())
    return out


def terms(t):
    s = " ".join(str(t.get(k, "")) for k in ("license", "licence", "source:license")).upper()
    return 2 if "SA" in s.replace("-", " ").split() else 1 if "ODBL" in s else 0


def rivers(a, fwd):
    out, w = [], BOX[a.chart]
    dated = table("rivers_dated.tsv")
    for g, p in polygons(a.src + "/vectors/ne_10m_rivers_lake_centerlines.zip"):
        if not any(k in (p["featurecla"] or "") for k in ("River", "Lake Centerline")) or g.bounds[2] < w[0] or g.bounds[0] > w[2] or g.bounds[1] > w[3] or g.bounds[3] < w[1]:
            continue
        for q in getattr(g, "geoms", [g]):
            parts = [(q, EVER, NEVER)]
            for r in dated:                                     # a river's bed that ran dry for some years: what lies in the ring has two lines, before and after
                if r["what"] == "dry" and (p["name"] or "") in r["name"].split(";"):
                    ring = Polygon([tuple(map(float, v.split())) for v in r["points"].split(";")])
                    new = []
                    for l, f, t in parts:
                        inside, outside = l.intersection(ring), l.difference(ring)
                        if not inside.is_empty:
                            new += [(inside, f, day(r["from"])), (inside, day(r["to"]), t)]
                        if not outside.is_empty:
                            new.append((outside, f, t))
                    parts = new
            for l, f, t in parts:
                out += line(RIVER, int(p["scalerank"] or 9), 0, f, t, p["name_en"] or p["name"] or "", transform(fwd.transform, l.segmentize(0.05)), 60)
    for r in dated:
        if r["what"] == "flows":
            l = smooth(LineString([tuple(map(float, v.split())) for v in r["points"].split(";")]))
            f = a.out + "/../work/beds.json"                    # chart_flood.py has looked for its bed in the ground
            for b in json.load(open(f)) if os.path.exists(f) else []:
                if b["name"] == r["name"] and b["first"] == r["from"] and b["begins"] == r["points"].split(";")[0]:
                    l = LineString(b["points"])
            out += line(RIVER, int(r["rank"]), int(r["width_m"]), day(r["from"]), day(r["to"]), r["name"], transform(fwd.transform, l), 30)
    print("rivers:", len(out), "lines")
    return out


def smooth(l, turns=4):
    """Corners cut (Chaikin): a line through towns drawn by hand becomes one that winds."""
    c = np.asarray(l.coords)
    for _ in range(turns):
        c = np.concatenate([c[:1], np.stack([0.75 * c[:-1] + 0.25 * c[1:], 0.25 * c[:-1] + 0.75 * c[1:]], 1).reshape(-1, 2), c[-1:]])
    return LineString(c)


class Net:
    """Natural Earth's railways as a graph: rail_missing.py's way of following a line through its towns."""
    def __init__(self, a, fwd):
        import rail_missing as R
        w = BOX[a.chart]
        self.at, self.next, self.cell = [], collections.defaultdict(dict), collections.defaultdict(list)
        for n in ("node", "nearest", "way"):
            setattr(self, n, getattr(R.Net, n).__get__(self))
        for g, p in polygons(a.src + "/vectors/ne_10m_railroads.zip"):
            if p["featurecla"] != "Railroad" or g.bounds[2] < w[0] or g.bounds[0] > w[2] or g.bounds[1] > w[3] or g.bounds[3] < w[1]:
                continue
            for q in getattr(g, "geoms", [g]):
                ids = [self.node(*v[:2], 1) for v in transform(fwd.transform, q).segmentize(400).coords]
                for x, y in zip(ids, ids[1:]):
                    if x != y:
                        self.next[x][y] = self.next[y][x] = math.dist(self.at[x], self.at[y])
        for k in [k for k in range(len(self.at)) if len(self.next[k]) == 1]:
            x, y = self.at[k]
            i, j = int(x // 1000), int(y // 1000)
            own = {k, *self.next[k]}
            for _ in range(2):
                own |= {w for v in own for w in self.next[v]}
            for m in [m for p in (-1, 0, 1) for q in (-1, 0, 1) for m in self.cell.get((i + p, j + q), ()) if m not in own]:
                if (d := math.dist(self.at[m], (x, y))) < 500:
                    self.next[k][m] = self.next[m][k] = d + 100


def rails(a, fwd):
    """OpenHistoricalMap's dated lines, and the lines of data/world/rail.tsv where it has none within 3 km."""
    out, there, km = ([], [], []), [], [0, 0, 0]
    seen = set()
    for lo in range(60, 147, 8):
        for e in json.load(open(f"{a.chart_src}/ohm_rail_{lo}.json"))["elements"]:
            t = e["tags"]
            if e["id"] in seen or t.get("service"):
                continue
            seen.add(e["id"])
            first, last = day(t.get("start_date")), day(t.get("end_date"), True)
            if first >= day("1946-01-01") or last <= 0 or (first == EVER and last == NEVER) or (t["railway"] in ("disused", "abandoned") and last == NEVER):
                continue
            pts = [(q["lon"], q["lat"]) for q in e["geometry"] if q]
            if len(pts) < 2:
                continue
            g = transform(fwd.transform, LineString(pts))
            gauge = int(re.match(r"\d*", str(t.get("gauge", "")))[0] or 0)
            gauge = gauge if 300 < gauge < 2000 else 762 if t["railway"] == "narrow_gauge" else 0
            k = terms(t)
            km[k] += g.length / 1000
            out[k].extend(line(RAIL, int(t["railway"] == "narrow_gauge" or 0 < gauge < 1000), gauge, first, last, t.get("name:en") or t.get("name") or "", g, 3))
            there.append((g, first, last))
    print("railways of OpenHistoricalMap: %.0f km free, %.0f km ODbL, %.0f km CC BY-SA" % tuple(km))
    tree = STRtree([g for g, *_ in there])
    net, added = Net(a, fwd), 0
    w = BOX[a.chart]
    for r in table("rail.tsv"):
        lonlat = [tuple(map(float, p.split())) for p in r["points"].split(";")]
        if not all(w[0] < x < w[2] and w[1] < y < w[3] for x, y in lonlat) or min(x for x, _ in lonlat) < 60:
            continue
        pts = [fwd.transform(*p) for p in lonlat]
        first, last = day(r["opened"]), day(r.get("closed"), True)
        whole, drawn = [], 0
        if "by hand" in r["note"] and len(pts) > 2:              # on no map of ours: a soft line through its places
            whole, drawn, pts = [smooth(LineString(pts), 3)], sum(math.dist(p, q) for p, q in zip(pts, pts[1:])) / 1000, []
        for p, q in zip(pts, pts[1:]):
            crow = math.dist(p, q)
            (d0, m), (d1, n) = net.nearest(*p), net.nearest(*q)
            way = net.way(m, n) if max(d0, d1) < 12000 else None
            c = [net.at[v] for v in way] if way else None
            if c and sum(math.dist(x, y) for x, y in zip(c, c[1:])) < 1.55 * crow + 15000:
                whole.append(LineString(c) if len(c) > 1 else None)
            else:                                               # not on Natural Earth: a soft line from place to place
                whole.append(LineString([p, q]))
                drawn += crow / 1000
        # What a dated line already has goes: pieces of 500 m with one of the same time near them.
        keep, km_ = [], 0
        for g in filter(None, whole):
            c = np.asarray(g.segmentize(500).coords)
            free = []
            for x, y in zip(c, c[1:]):
                m = Point((x + y) / 2)
                free.append(not any(there[k][1] <= max(first, 1339) and there[k][2] > max(first, 0) for k in tree.query(m, "dwithin", 3000)))
            i = 0
            while i < len(free):
                j = i
                while j < len(free) and free[j] == free[i]:
                    j += 1
                if free[i] and (j - i) * 0.5 > 4:
                    keep.append(LineString(c[max(0, i - 3):min(len(c), j + 4)]))
                    km_ += (j - i) * 0.5
                i = j
        added += km_
        if a.talk:
            print(f"  {r['line'][:44]:44} {r['opened']:10} {km_:6.0f} km new of {sum(g.length for g in filter(None, whole)) / 1000:6.0f}, {drawn:.0f} km drawn by hand")
        for g in keep:
            out[0].extend(line(RAIL, int(int(r["gauge_mm"]) < 1000), int(r["gauge_mm"]), first, last, r["line"], g, 30))
    print(f"and {added:.0f} km by data/world/rail.tsv")
    return out


def depth(a, etopo, shores):
    """asia.depth, form and scale of depth.py, from ETOPO 2022 (NOAA, public domain) at 60 arc-seconds; sea is what hangs together with the great water by globe.py's shores."""
    from osgeo import gdal
    z, shore = gdal.Open(f'NETCDF:"{etopo}":z').ReadAsArray()[::-1], np.load(shores, mmap_mode="r")
    back = Transformer.from_crs(B.PROJ, 4326, always_xy=True)
    v, sea = np.zeros((SIDE, SIDE), np.uint8), np.zeros((SIDE, SIDE), bool)
    for j in range(0, SIDE, 128):
        lon, lat = back.transform(*np.meshgrid(B.X0 + (np.arange(SIDE) + 0.5) * 1000, B.Y0 + (np.arange(j, j + 128) + 0.5) * 1000))
        at = np.clip(((lat + 90) * 60).astype(int), 0, 10799), ((lon + 180) * 60).astype(int) % 21600
        sea[j:j + 128] = shore[at] < 0.3
        v[j:j + 128] = np.clip(np.rint(np.sqrt(np.maximum(-z[at], 1.0) * 16.0)), 1, 255)
    lab, _ = nd.label(sea, np.ones((3, 3), int))
    size = np.bincount(lab.ravel())
    size[0] = 0
    v[size[lab] < 50000] = 0
    c = zstandard.compress(v.tobytes(), 19)
    f = f"{a.out}/{a.chart}.depth"
    open(f, "wb").write(struct.pack("<8sII", b"WW2DEEP1", SIDE, len(c)) + c)
    print(f, len(c), "bytes,", int((v > 0).sum()), "km2 of sea")


def look(a, hilda):
    """asia.land, form of land.py: the tints of the ground, how fields lie, how much of the wood has needles, by squares of 2 km. The kinds of land are Europe's still: dry lands take the south's,
    the Soviet Union and Manchuria Russia's. Needles: HILDA+ 1.0 (CC BY 4.0), whose kinds of wood are good even where its history is not."""
    from osgeo import gdal
    from land import GERMAN, SOUTH, RUSSIAN, HUGE
    n = 4096
    back = Transformer.from_crs(B.PROJ, 4326, always_xy=True)
    lon, lat = back.transform(*np.meshgrid(B.X0 + (np.arange(n) + 0.5) * 2000, B.Y0 + (np.arange(n) + 0.5) * 2000))
    rows, _ = globe_areas(a.globe)
    unit = np.array([""] + [r[0] for r in rows])
    area = np.load(a.out + "/../areas.npy", mmap_mode="r")[1::2, 1::2]
    area = area[tuple(nd.distance_transform_edt(area == 0, return_distances=False, return_indices=True))]
    y, x = np.mgrid[0:n, 0:n]                                 # and the edges of provinces wander, by up to 40 km
    off = lambda s: (B.smooth(x * 2000.0, y * 2000.0, 90000, s) - 0.5) * 34 + (B.smooth(x * 2000.0, y * 2000.0, 24000, s + 1) - 0.5) * 16 + (B.smooth(x * 2000.0, y * 2000.0, 8000, s + 2) - 0.5) * 7
    area = area[np.clip(y + off(51), 0, n - 1).astype(int), np.clip(x + off(54), 0, n - 1).astype(int)]
    of = lambda *who: np.isin(area, [i for i, u in enumerate(unit) if u.startswith(who)])
    soviet = of("RUS", "KAZ", "UZB", "TKM", "KGZ", "TJK") & ~of("RUS-2605")
    # Degrees, to and fro: long waves and short ones, so that one tint goes over into the other in patches and no straight line is seen from above.
    wave = (B.smooth(lon * 111000, lat * 111000, 130000, 5) - 0.5) * 2.0 + (B.smooth(lon * 111000, lat * 111000, 21000, 6) - 0.5) * 1.8 + (B.smooth(lon * 111000, lat * 111000, 9000, 7) - 0.5) * 1.6
    manchuria = of("CHN-1813", "CHN-1828", "CHN-1839", "MNG")
    dry = of("AFG", "PAK", "IRN", "UZB", "TKM", "TJK", "KGZ", "CHN-1756", "CHN-1150", "CHN-1803", "CHN-1838") | (of("IND") & (lon + wave < 86) & ~((lon < 77.3) & (lat < 13)) & (lat + wave < 31.5)) | (of("CHN") & (lat + wave > 33.4) & ~manchuria) \
        | (np.hypot((lon - 95.2) / 1.1, (lat - 21) / 1.8) + wave / 6 < 1)                # with Burma's dry zone round Mandalay
    style = np.where(dry, SOUTH, np.where(soviet | manchuria, RUSSIAN, GERMAN))
    # How it is farmed: data/world/farming_asia.tsv. A square of Asia's own farming has 128 set, and its other bits mean something else than Europe's (map::Look in src/map/land.hpp):
    # 1 | 2 the tint (green, dry, Russia's), 4 only half of its blocks are paddy, 8 | 16 narrow, paddy or small dry fields, 32 | 64 when the rice stands in water.
    far = np.zeros((n, n), np.uint8)
    lo, la = lon + wave * 0.30, lat + wave[::-1, ::-1] * 0.22
    for r in table("farming_asia.tsv"):
        at = of(*r["land"].split(","))
        for name, v, sign in (("west", lo, 1), ("south", la, 1), ("east", lo, -1), ("north", la, -1)):
            if r[name]:
                at &= sign * v >= sign * float(r[name])
        kind = {"narrow": 0, "paddy": 1, "small": 2, "huge": 3}[r["farming"]]
        far[at] = 0 if kind == 3 else 128 | kind << 3 | (4 if int(r["share"]) < 58 else 0) | (["temperate", "twice", "monsoon", "south"].index(r["water"]) << 5 if kind == 1 else 0)
    v = gdal.Warp("", hilda, format="MEM", dstSRS=B.WKT, outputBounds=(B.X0, B.Y0, B.X0 + B.ROOT, B.Y0 + B.ROOT), width=n, height=n, resampleAlg="near", dstNodata=99).ReadAsArray()[::-1]
    needle = np.where(np.isin(v, (41, 43)), 1.0, np.where(v == 45, 0.5, 0.0)).astype(np.float32)
    share = (nd.uniform_filter(needle, 13) + 0.03 * np.clip((lat - 40) / 15, 0.0, 0.8)) / (nd.uniform_filter((v // 10 == 4).astype(np.float32), 13) + 0.03)
    raw = np.where(far, far | np.select([style == SOUTH, style == RUSSIAN], [1, 2], 0), style | HUGE << 3).astype(np.uint8).tobytes() + np.clip(share * 255, 0, 255).astype(np.uint8).tobytes()
    z = zstandard.compress(raw, 12)
    open(f"{a.out}/{a.chart}.land", "wb").write(struct.pack("<8sII", b"WW2LAND1", n, len(z)) + z)
    at = lambda lo, la: (int((lambda p: p[1] - B.Y0)(Transformer.from_crs(4326, B.PROJ, always_xy=True).transform(lo, la)) / 2000), int((Transformer.from_crs(4326, B.PROJ, always_xy=True).transform(lo, la)[0] - B.X0) / 2000))
    print(f"{a.out}/{a.chart}.land", len(z), "bytes;", *(f"{t}: {'dry' if dry[at(lo, la)] else 'green'}, needles {share[at(lo, la)]:.2f};" for t, lo, la in (("Shanghai", 121, 31.2), ("Peiping", 116.4, 39.6), ("Delhi", 77.2, 28.6), ("Lahore", 74, 31.4),
          ("Rangoon", 96.2, 17.2), ("Tokyo", 139.3, 35.8), ("Harbin", 126.6, 45.6), ("Irkutsk", 104, 53), ("Kweilin", 110.3, 25.2), ("Urga", 107, 47.9))))


def main():
    p = argparse.ArgumentParser()
    p.add_argument("chart", choices=chart.CHARTS)
    p.add_argument("--depth", nargs=2, metavar=("ETOPO60.nc", "STEPS/land.npy"), help="only the depth of the sea")
    p.add_argument("--look", metavar="HILDA1939_WORLD.tif", help="only the tints of the land")
    for n in ("src", "chart-src", "globe", "out"):
        p.add_argument("--" + n, required=True)
    p.add_argument("--areas", action="store_true")
    p.add_argument("--lines", action="store_true")
    p.add_argument("--talk", action="store_true")
    a = p.parse_args()
    chart.use(a.chart)
    fwd = Transformer.from_crs(4326, B.PROJ, always_xy=True)
    if a.depth:
        return depth(a, *a.depth)
    if a.look:
        return look(a, a.look)
    if a.areas or not a.lines:
        areas(a, fwd)
    if a.lines or not a.areas:
        free, odbl, bysa = rails(a, fwd)
        places = towns(a, fwd, np.load(a.out + "/../areas.npy", mmap_mode="r"))
        for name, places, lines in ((a.chart + ".vec", places, rivers(a, fwd) + free), (a.chart + "-odbl.vec", [], odbl), (a.chart + "-bysa.vec", [], bysa)):
            b = b"WW2VEC2\0" + struct.pack("<I", len(places)) + b"".join(places) + struct.pack("<I", len(lines)) + b"".join(lines)
            open(f"{a.out}/{name}.new", "wb").write(b)
            os.replace(f"{a.out}/{name}.new", f"{a.out}/{name}")
            print(name, len(b), "bytes,", len(lines), "lines")


if __name__ == "__main__":
    main()
