#!/usr/bin/env python3
"""Check the orders of battle in data/oob and draw them on the 1939 map.

    tools/dev/run python3 tools/oob/check.py [--vec europe.vec] [--png OUT.png] [--at LON LAT WIDTH_KM] [--nation NAME]

Returns 0 when nothing is wrong. "note" lines are for the reader and do not fail the check.
"""
import argparse, datetime, math, os, re, struct, sys
import numpy as np
import zstandard
from pyproj import CRS, Transformer

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DATA = ROOT + "/data/oob/"
PROJ = CRS.from_proj4("+proj=laea +lat_0=52 +lon_0=20 +datum=WGS84 +units=m +no_defs")
FWD, BACK = Transformer.from_crs(4326, PROJ, always_xy=True), Transformer.from_crs(PROJ, 4326, always_xy=True)
X0, Y0 = -4096000.0, -3686400.0
LEVELS = ["army_group", "front", "army", "corps", "division", "brigade"]
CONFIDENCE = ("high", "medium", "low")
CLOSEST_KM = 1.5                    # two divisions nearer than this are taken for a mistake

# Nations whose land has another name on the map.
SAME_LAND = {
    "Italy": {"Albania", "Libya", "Dodecanese"}, "France": {"Tunisia", "French Morocco", "Syria", "Lebanon"},
    "United Kingdom": {"Egypt", "Palestine", "Malta", "Gibraltar", "Cyprus", "Iraq", "Transjordan"},
}
# Troops that stood in another country on the day, and why.
ABROAD = {
    ("Germany", "Slovakia"): "marched through Slovakia under the treaty of 23 March 1939",
    ("Germany", "Danzig"): "raised secretly inside the Free City during the summer of 1939",
}
# Formations raised later stand on ground taken by then.
TAKEN = {("Germany", "Poland"), ("Germany", "Danzig")}
# Published totals: nation, what is counted, lowest and highest accepted, where the number comes from.
TOTALS = [
    ("Germany", "divisions in the east", lambda u, top: u["level"] == "division" and top in ("ger_ag_n", "ger_ag_s"), 54, 62,
     "54 to 60 in most histories; ours adds Panzer Division Kempf, the 7th Air Division and three 4th wave divisions still on the way"),
    ("Germany", "divisions in the west", lambda u, top: u["level"] == "division" and top == "ger_ag_c", 43, 46, "about 43; ours counts the 4th wave divisions still forming"),
    ("Germany", "1st wave infantry divisions", lambda u, top: u["type"].endswith("1st wave"), 35, 35, "35 (Tessin)"),
    ("Germany", "2nd wave infantry divisions", lambda u, top: u["type"].endswith("2nd wave"), 16, 16, "16 (Tessin)"),
    ("Germany", "3rd wave infantry divisions", lambda u, top: u["type"].endswith("3rd wave"), 20, 20, "20 (Tessin)"),
    ("Germany", "4th wave infantry divisions", lambda u, top: u["type"].endswith("4th wave"), 14, 14, "14 (Tessin)"),
    ("Poland", "planned divisions", lambda u, top: u["level"] == "division" and "improvised" not in u["type"], 39, 39, "30 regular and 9 reserve"),
    ("Poland", "cavalry, motorised and mountain brigades", lambda u, top: re.search("cavalry|motorised|mountain", u["type"]) and u["level"] == "brigade", 16, 16, "11, 2 and 3"),
    ("Soviet Union", "front divisions ready by 18 September", lambda u, top: u["level"] == "division" and top in ("sov_bf", "sov_uf") and u["available"] <= "1939-09-18", 33, 38, "33 or more"),
    ("Soviet Union", "front tank and motorised brigades ready by 18 September", lambda u, top: u["level"] == "brigade" and top in ("sov_bf", "sov_uf") and u["available"] <= "1939-09-18", 11, 20, "11 or more"),
    ("Soviet Union", "rifle divisions of the two fronts by the end of September", lambda u, top: "rifle division" in u["type"] and top in ("sov_bf", "sov_uf"), 53, 53, "53 in the archive's list of the active army"),
    ("Soviet Union", "cavalry divisions of the two fronts", lambda u, top: "cavalry" in u["type"] and top in ("sov_bf", "sov_uf"), 13, 13, "13 in the same list"),
]
COLUMNS = {
    "division_types": "type nation name men horses trucks tanks guns at_guns battalions speed_km_day motorised armoured source",
    "units": "id parent nation level type name commander lat lon strength_pct available source confidence",
    "units_later": "id parent nation level type name commander lat lon strength_pct available source confidence",
    "unit_names": "id native_name place note",
    "moves": "id date lat lon place condition source",
    "timeline": "date nation event condition fallback source",
    "timeline_actions": "date nation action target amount note",
    "company_layout": "type company_type count role source",
    "company_types": "company_type nation status branch men weapons vehicles source",
    "sources": "key title where used_for",
}

errors, notes = [], []


def table(name, optional=False):
    path = DATA + name + ".tsv"
    if not os.path.exists(path):
        if not optional:
            errors.append(f"{name}.tsv is missing")
        return []
    lines = open(path, encoding="utf-8").read().split("\n")
    want = COLUMNS[name].split()
    if lines[0].split("\t") != want:
        errors.append(f"{name}.tsv: columns are {lines[0]!r}")
        return []
    rows = []
    for i, l in enumerate(lines[1:], 2):
        if not l or l[0] == "#":
            continue
        c = l.split("\t")
        if len(c) != len(want):
            errors.append(f"{name}.tsv:{i}: {len(c)} columns, not {len(want)}")
        elif any(v != v.strip() for v in c):
            errors.append(f"{name}.tsv:{i}: spaces around a value")
        else:
            rows.append(dict(zip(want, c), line=i))
    return rows


class Map:
    """Countries, places, borders and ownership out of europe.vec (the layout is described in tools/map/vectors.py)."""

    def __init__(self, path):
        b, at = open(path, "rb").read(), 8

        def u(f):
            nonlocal at
            v = struct.unpack_from("<" + f, b, at)
            at += struct.calcsize("<" + f)
            return v

        def s():
            nonlocal at
            n, = u("H")
            at += n
            return b[at - n:at].decode()
        self.countries = [(*u("BBBBfff"), s()) for _ in range(u("I")[0])]
        self.places = [(*u("ffIBBB"), s()) for _ in range(u("I")[0])]
        self.lines = []
        for _ in range(u("I")[0]):
            k, r, n = u("BBI")
            if k < 2:
                self.lines.append((k, r, np.frombuffer(b, "<i4", 2 * n, at).reshape(-1, 2) / 10))
            at += 8 * n
        side, z = u("II")
        self.owner = np.frombuffer(zstandard.decompress(b[at:at + z]), np.uint8).reshape(side, side)
        self.name = {c[0]: c[-1] for c in self.countries}

    def at(self, x, y):
        v = int(self.owner[int((y - Y0) / 1000), int((x - X0) / 1000)])
        return self.name.get(v, "sea" if v == 0 else "off the map")

    def near(self, x, y, reach=1):
        return {self.at(x + i * 1000, y + j * 1000) for i in range(-reach, reach + 1) for j in range(-reach, reach + 1)}


def number(row, key, where, low=0, high=1e9):
    try:
        v = float(row[key])
        if not low <= v <= high:
            errors.append(f"{where}: {key} is {row[key]}")
        return v
    except ValueError:
        errors.append(f"{where}: {key} is {row[key]!r}, not a number")
        return 0.0


def date(row, key, where):
    try:
        return datetime.date.fromisoformat(row[key])
    except ValueError:
        errors.append(f"{where}: {key} is {row[key]!r}, not a date")


def sources_known(row, keys, where):
    if not row["source"]:
        errors.append(f"{where}: no source")
    for k in re.split(r"[,;]", re.sub(r"\([^)]*\)", "", row["source"])):
        if k.strip() not in keys:
            errors.append(f"{where}: source {k.strip()!r} is not in sources.tsv")


def check(m):
    keys = {r["key"] for r in table("sources")}
    types = {}
    for r in table("division_types"):
        w = f"type {r['type']}"
        if r["type"] in types:
            errors.append(f"{w}: twice")
        types[r["type"]] = r
        if r["nation"] not in m.name.values():
            errors.append(f"{w}: nation {r['nation']!r} is not on the map")
        for k, hi in (("men", 40000), ("horses", 12000), ("trucks", 6000), ("tanks", 700), ("guns", 200), ("at_guns", 200), ("battalions", 25)):
            number(r, k, w, 0, hi)
        number(r, "speed_km_day", w, 5, 200)
        for k in ("motorised", "armoured"):
            if r[k] not in ("0", "1"):
                errors.append(f"{w}: {k} is {r[k]!r}")
        if r["motorised"] == "1" and float(r["horses"] or 0) > 500:
            notes.append(f"{w}: motorised, with {r['horses']} horses")
        sources_known(r, keys, w)

    units = table("units")
    later = table("units_later", True)
    for r in later:
        r["later"] = True
        if r["available"] <= "1939-09-01":
            errors.append(f"units_later.tsv: {r['id']} is ready on {r['available']}, so it belongs in units.tsv")
    units += later
    by = {}
    for r in units:
        if r["id"] in by:
            errors.append(f"unit {r['id']}: twice")
        by[r["id"]] = r
    used = set()
    for r in units:
        w = f"unit {r['id']} ({r['name']})"
        r["x"] = None
        if r["nation"] not in m.name.values():
            errors.append(f"{w}: nation {r['nation']!r} is not on the map")
        if r["level"] not in LEVELS:
            errors.append(f"{w}: level {r['level']!r}")
            continue
        if r["confidence"] not in CONFIDENCE:
            errors.append(f"{w}: confidence {r['confidence']!r}")
        sources_known(r, keys, w)
        p = by.get(r["parent"])
        if r["parent"] and not p:
            errors.append(f"{w}: parent {r['parent']!r} does not exist")
        elif p:
            if p["nation"] != r["nation"]:
                errors.append(f"{w}: parent belongs to {p['nation']}")
            if p["level"] in ("division", "brigade") or LEVELS.index(p["level"]) > LEVELS.index(r["level"]):
                errors.append(f"{w}: a {r['level']} cannot stand under a {p['level']}")
        if r["level"] in ("division", "brigade"):
            t = types.get(r["type"])
            used.add(r["type"])
            if not t:
                errors.append(f"{w}: type {r['type']!r} is not in division_types.tsv")
            elif t["nation"] != r["nation"]:
                errors.append(f"{w}: type belongs to {t['nation']}")
            number(r, "strength_pct", w, 1, 160)
            date(r, "available", w)
        if not r["lat"]:
            errors.append(f"{w}: no position")
            continue
        lon, lat = number(r, "lon", w, -25, 60), number(r, "lat", w, 34, 72)
        r["x"], r["y"] = FWD.transform(lon, lat)
        here = m.near(r["x"], r["y"])
        ok = {r["nation"]} | SAME_LAND.get(r["nation"], set())
        if m.at(r["x"], r["y"]) not in ok:
            others = here - ok - {"sea"}
            if (r["nation"], m.at(r["x"], r["y"])) in ABROAD or ("later" in r and (r["nation"], m.at(r["x"], r["y"])) in TAKEN):
                pass
            elif here & ok and m.at(r["x"], r["y"]) == "sea":
                pass                                    # a port: the cell itself is water
            else:
                errors.append(f"{w}: {lon} {lat} lies in {m.at(r['x'], r['y'])}" + (f", next to {', '.join(sorted(others))}" if others else ""))
    for r in units:                                     # no unit above itself
        seen, p = set(), r["id"]
        while p in by and p not in seen:
            seen.add(p)
            r["top"], p = p, by[p]["parent"]
        if p:
            errors.append(f"unit {r['id']}: its parents go round in a circle or end nowhere")
    for t in sorted(set(types) - used):
        notes.append(f"type {t}: no unit uses it")
    lower = [r for r in units if "later" not in r and r["level"] in ("division", "brigade") and r["x"] is not None]
    for i, a in enumerate(lower):
        for b in lower[i + 1:]:
            d = math.hypot(a["x"] - b["x"], a["y"] - b["y"]) / 1000
            if d < CLOSEST_KM:
                errors.append(f"{a['id']} and {b['id']} are {d:.1f} km apart")

    for r in table("moves", True):
        w = f"moves.tsv, {r['id']} on {r['date']}"
        if r["id"] not in by:
            errors.append(f"{w}: no such unit")
        date(r, "date", w)
        here = m.near(*FWD.transform(number(r, "lon", w, -25, 60), number(r, "lat", w, 34, 72)))
        if not here - {"sea"}:
            errors.append(f"{w}: in the sea")
        sources_known(r, keys, w)

    names = table("unit_names")
    have = {r["id"] for r in names}
    for i in sorted(set(by) - have):
        errors.append(f"unit {i}: not in unit_names.tsv")
    for i in sorted(have - set(by)):
        errors.append(f"unit_names.tsv: {i} is no unit")

    ctypes = {r["company_type"]: r for r in table("company_types", True)}
    code = open(ROOT + "/src/sim/data.cpp", encoding="utf-8").read()
    in_code = set(re.findall(r'\{"([^"]+)",\s*Branch::', code))
    for n, r in ctypes.items():
        if (r["status"] == "in game") != (n in in_code):
            errors.append(f"company type {n}: status is {r['status']!r}, but src/sim/data.cpp says otherwise")
        sources_known(r, keys, f"company type {n}")
    # What a company brings, from the game's own table where it has the type, to compare a layout with its division's totals.
    GUNS = {"kAt37pl": "at_guns", "kAt37de": "at_guns", "kField75": "guns", "kHow105": "guns"}
    NAMES = {"37 mm Pak 36": "at_guns", "37 mm Bofors": "at_guns", "45 mm anti-tank guns": "at_guns"}
    brings = {}
    for n, r in ctypes.items():
        d = {"men": number(r, "men", f"company type {n}", 5, 600), "at_guns": 0, "guns": 0, "tanks": 0, "cars": 0}
        if n in in_code:
            row = re.search(re.escape('{"' + n + '"') + r",\s*Branch::\w+,\s*(\d+),\s*(\{\{.*?\}\})", code)
            if int(row[1]) != d["men"]:
                errors.append(f"company type {n}: {r['men']} men, {row[1]} in src/sim/data.cpp")
            for k, v in re.findall(r"\{(k\w+), (\d+)\}", row[2]):
                if k in GUNS:
                    d[GUNS[k]] += int(v)
        for k, v in re.findall(r"([^:,]+):(\d+)", r["weapons"]):
            if k in NAMES:
                d[NAMES[k]] += int(v)
            elif re.search(r"mm (field guns|howitzers|guns|mountain guns)$", k):
                d["guns"] += int(v)
        d["cars" if r["branch"] == "ArmouredCar" else "tanks"] = sum(int(v) for _, v in re.findall(r"([^:,]+):(\d+)", r["vehicles"]))
        brings[n] = d
    layout = {}
    for r in table("company_layout", True):
        w = f"layout of {r['type']}, {r['company_type']}"
        if r["type"] not in types:
            errors.append(f"{w}: no such division type")
        if r["company_type"] not in ctypes:
            errors.append(f"{w}: no such company type")
        else:
            n = number(r, "count", w, 1, 100)
            t = layout.setdefault(r["type"], {"companies": 0, "men": 0, "at_guns": 0, "guns": 0, "tanks": 0, "cars": 0})
            t["companies"] += n
            for k, v in brings[r["company_type"]].items():
                t[k] += n * v
        sources_known(r, keys, w)
    for t, l in layout.items():
        if t not in types:
            continue
        share = l["men"] / float(types[t]["men"])
        if not 0.35 <= share <= 1.02:
            errors.append(f"layout of {t}: {l['companies']:.0f} companies hold {share:.0%} of its men")
        if not l["tanks"] or t.startswith("Polish cavalry"):
            l["tanks"] += l["cars"]                     # the types count armoured cars where there is nothing heavier
        for k in ("tanks", "guns", "at_guns"):
            have, want = l[k], float(types[t][k])
            if abs(have - want) > max(6, 0.3 * want):
                errors.append(f"layout of {t}: {have:.0f} {k}, its type has {want:.0f}")

    last, known = None, set()
    for r in table("timeline", True):
        w = f"timeline {r['date']} {r['event'][:40]}"
        d = date(r, "date", w)
        if d and last and d < last:
            errors.append(f"{w}: out of order")
        last = d or last
        known.add((r["date"], r["nation"]))
        if r["nation"] not in m.name.values():
            errors.append(f"{w}: nation {r['nation']!r} is not on the map")
        for k in ("event", "condition", "fallback"):
            if not r[k]:
                errors.append(f"{w}: no {k}")
        sources_known(r, keys, w)

    ACTIONS = "war peace armistice capitulate ally mobilise attack enter leave transit bases annex gain cede border".split()
    for r in table("timeline_actions", True):
        w = f"timeline_actions.tsv: {r['date']} {r['nation']} {r['action']}"
        if (r["date"], r["nation"]) not in known:
            errors.append(f"{w}: no such row in timeline.tsv")
        if r["action"] not in ACTIONS:
            errors.append(f"{w}: unknown action")
        if r["target"] and r["target"] not in m.name.values():
            errors.append(f"{w}: target {r['target']!r} is not on the map")

    if layout:
        print("companies per division: " + ", ".join(f"{t} {l['companies']:.0f}" for t, l in layout.items()))
    print("%-16s %5s %5s %8s %9s %7s %6s %6s   ready on 1 September" % ("nation", "divs", "brigs", "bns", "men", "horses", "tanks", "guns"))
    for n in sorted({r["nation"] for r in units}, key=lambda n: -sum(r["nation"] == n for r in units)):
        l = [r for r in lower if r["nation"] == n and r["type"] in types]
        total = lambda k: sum(float(types[r["type"]][k]) * float(r["strength_pct"]) / 100 for r in l)
        ready = sum(r["level"] == "division" and r["available"] <= "1939-09-01" for r in l)
        print("%-16s %5d %5d %8.0f %9.0f %7.0f %6.0f %6.0f   %d divisions" % (n, sum(r["level"] == "division" for r in l), sum(r["level"] == "brigade" for r in l),
              total("battalions"), total("men"), total("horses"), total("tanks"), total("guns"), ready))
    for nation, what, test, low, high, why in TOTALS:
        l = [r for r in units if r["nation"] == nation and "later" not in r]
        if not l:
            continue
        n = sum(bool(test(r, r["top"])) for r in l)
        print(f"{nation}: {n} {what} (published: {why})")
        if not low <= n <= high:
            errors.append(f"{nation}: {n} {what}, expected {low} to {high}")
    return units


COLOUR = {"Germany": (45, 55, 45), "Poland": (190, 20, 30), "Soviet Union": (150, 0, 0), "France": (20, 50, 160), "United Kingdom": (150, 90, 20)}


def draw(m, units, path, at, nation):
    from PIL import Image, ImageDraw, ImageFont
    W, H = 2400, 1600
    if at:
        (cx, cy), w = FWD.transform(at[0], at[1]), at[2] * 1000
    else:
        cx, cy, w = -190e3, 160e3, 5200e3
    px = w / W
    xs = ((cx + (np.arange(W) - W / 2) * px - X0) / 1000).astype(int).clip(0, m.owner.shape[1] - 1)
    ys = ((cy - (np.arange(H) - H / 2) * px - Y0) / 1000).astype(int).clip(0, m.owner.shape[0] - 1)
    pal = np.full((256, 3), 90, np.uint8)
    pal[0] = (176, 196, 210)
    for c in m.countries:
        pal[c[0]] = [(v + 2 * 255) // 3 for v in c[1:4]]
    im = Image.fromarray(pal[m.owner[ys][:, xs]])
    d = ImageDraw.Draw(im)
    font = lambda n: ImageFont.truetype("/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf", n)
    f, fs = font(12), font(11)
    spot = lambda x, y: ((x - cx) / px + W / 2, (cy - y) / px + H / 2)
    for k, r, q in m.lines:
        if k == 0 or r <= (4 if px > 1000 else 8):
            d.line([spot(x, y) for x, y in q], fill=(120, 60, 60) if k == 0 else (120, 150, 190), width=2 if k == 0 else 1)
    for x, y, pop, rank, cap, o, n in m.places:
        X, Y = spot(x, y)
        if 0 < X < W and 0 < Y < H and rank <= (2 if px > 1500 else 6 if px > 600 else 9 if px > 250 else 11):
            d.rectangle((X - 1, Y - 1, X + 1, Y + 1), fill=(90, 90, 90))
            d.text((X + 3, Y - 6), n, fill=(110, 110, 110), font=fs)
    for level in ("army", "corps", "division", "brigade"):
        for r in units:
            if r["level"] != level or r["x"] is None or (nation and r["nation"] != nation):
                continue
            X, Y = spot(r["x"], r["y"])
            if not (0 < X < W and 0 < Y < H):
                continue
            c = COLOUR.get(r["nation"], (40, 40, 40))
            s = {"army": 8, "corps": 5, "division": 6, "brigade": 4}[level]
            if level in ("army", "corps"):
                if px < 1500:
                    d.ellipse((X - s, Y - s, X + s, Y + s), outline=c, width=2)
            else:
                late = r["available"] > "1939-09-01"
                d.rectangle((X - s, Y - s * 0.7, X + s, Y + s * 0.7), fill=None if late else c, outline=c, width=2)
            if px < 700 and (level != "corps" or px < 300):
                name = re.sub(r" (Infantry|Cavalry|Rifle)? ?(Division|Brigade).*", "", r["name"])
                d.text((X + s + 2, Y - 8), name, fill=c, font=f)
    im.save(path)


def main():
    a = argparse.ArgumentParser()
    a.add_argument("--vec", default=os.path.join(os.environ.get("WW2_DATA", os.path.expanduser("~/ww2-data/out")), "europe.vec"))
    a.add_argument("--png")
    a.add_argument("--at", type=float, nargs=3)
    a.add_argument("--nation")
    a = a.parse_args()
    m = Map(a.vec)
    units = check(m)
    for n in notes:
        print("note:", n)
    for e in errors:
        print("WRONG:", e)
    if a.png:
        draw(m, [u for u in units if u.get("x") is not None and "later" not in u], a.png, a.at, a.nation)
    print("%d units, %d wrong" % (len(units), len(errors)))
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
