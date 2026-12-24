#!/usr/bin/env python3
"""Check the orders of battle in data/oob and draw them on the 1939 map.

    tools/dev/run python3 tools/oob/check.py [--vec europe.vec] [--png OUT.png] [--at LON LAT WIDTH_KM] [--nation NAME] [--air] [--day DATE]

Returns 0 when nothing is wrong. "note" lines are for the reader and do not fail the check.
"""
import argparse, collections, datetime, math, os, re, struct, sys
import numpy as np
import zstandard
from pyproj import CRS, Transformer

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DATA = ROOT + "/data/oob/"
PROJ = CRS.from_proj4("+proj=laea +lat_0=52 +lon_0=20 +datum=WGS84 +units=m +no_defs")
FWD, BACK = Transformer.from_crs(4326, PROJ, always_xy=True), Transformer.from_crs(PROJ, 4326, always_xy=True)
X0, Y0 = -4096000.0, -3686400.0
LEVELS = ["army_group", "front", "army", "corps", "division", "brigade", "regiment", "battalion"]
PARTS = ("regiment", "battalion")    # counted in the division or brigade above them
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
    ("Poland", "Danzig"): "the transit depot on the Westerplatte, kept there by treaty",
}
# Formations raised later, and those on the maps of the three days, also stand on ground taken by then or lent to them: from which day.
TAKEN = {
    ("Germany", "Poland"): "1939-09-01", ("Germany", "Danzig"): "1939-09-01", ("Germany", "Norway"): "1940-04-09", ("Germany", "Denmark"): "1940-04-09",
    ("Germany", "France"): "1940-05-20", ("Germany", "Romania"): "1940-10-12", ("Soviet Union", "Poland"): "1939-09-17", ("Soviet Union", "Finland"): "1940-03-13",
    ("Soviet Union", "Estonia"): "1940-06-17", ("Soviet Union", "Latvia"): "1940-06-17", ("Soviet Union", "Lithuania"): "1940-06-15",
    ("Soviet Union", "Romania"): "1940-06-28", ("Hungary", "Romania"): "1940-09-05", ("United Kingdom", "France"): "1939-09-10", ("United Kingdom", "Greece"): "1941-03-07",
    ("Poland", "France"): "1939-10-01", ("Poland", "Syria"): "1940-04-12", ("Poland", "United Kingdom"): "1940-06-25",
    ("United Kingdom", "Norway"): "1940-04-14", ("France", "Norway"): "1940-04-19", ("Poland", "Norway"): "1940-05-08",
}
# The day files units_DATE.tsv: whose divisions must be there in full. Everything else in them is a choice.
DAYS = {"1939-11-30": ("Finland",), "1940-04-09": ("Norway", "Denmark"), "1940-05-10": ("Germany", "France", "Belgium", "Netherlands")}
CHANGES = ("rename", "convert", "into", "furlough", "disband")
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
    "unit_changes": "id date change into name type ready source confidence note needs",
    "rebuilt": "id date when made_of becomes source confidence note",
    "ships": "id nation name kind class tons launched commissioned group base lat lon state note lost fate source confidence",
    "ships_1936-01-01": "id nation name kind class tons launched commissioned group base lat lon state note lost fate source confidence",
    "small_craft": "id nation name kind class tons launched commissioned group base lat lon state note lost fate source confidence number",
    "small_craft_classes": "class nation kind tons speed_kn men guns light_guns torpedo_tubes mines depth_charge_throwers source confidence",
    "merchant_fleets": "nation day ships tons motor_tons oil_fired_tons source confidence note",
    "sea_routes": "id kind from from_lat from_lon to to_lat to_lon cargo tons_year ships_month months flags source confidence note",
    "sea_losses": "month side group what ships tons source confidence note",
    "submarines": "id nation name class tons launched commissioned flotilla state note lost fate source confidence",
    "submarine_flotillas": "id nation name commander base lat lon boats classes source confidence note",
    "ships_1940-04-09": "group target ship class commander troops lat lon position fate source confidence",
    **{"units_" + d: "id parent nation level type name commander lat lon strength_pct available source confidence" for d in DAYS},
    "units_later": "id parent nation level type name commander lat lon strength_pct available source confidence",
    "unit_names": "id native_name place note",
    "moves": "id date lat lon place condition source",
    "timeline": "date nation event condition fallback source",
    "timeline_actions": "date nation action target amount note",
    "company_layout": "type company_type count role source",
    "company_types": "company_type nation status branch men weapons vehicles source establishment horses vehicles_all motorcycles equipment native_name establishment_source march assault typical",
    "weapons": "name range soft noise shots hit500 p100 p500 p1000 indirect minutes min_range smoke air_range air calibre_mm shell_kg velocity_ms basis source note rate",
    "vehicles": "name front side road cross crew tonnes weapon gun basis source note",
    "equipment": "id name nation kind design battle_name calibre_mm note source",
    "support_units": "id name nation kind men horses vehicles motorcycles equipment native_name source confidence",
    "formations": "id nation level name native_name note source confidence",
    "characters": "id dial value why source",
    "purged": "id day what source",
    "ranks": "nation grade rank post",
    "commanders": "id name also nation rank_1936 rank_1939 rank_1940 rank_highest born died posts_1939 posts_1940 posts_other war_crimes note wikidata source confidence",
    "structure": "owner part_kind part count role note source confidence",
    "sources": "key title where used_for",
    "corps_troops": "id parent nation type name lat lon available source confidence note",
    "corps_troop_types": "type arm moves men horses lorries guns gun tanks tank companies source confidence note",
    "air_units": "id parent nation level role name commander base lat lon aircraft strength serviceable as_of supports source confidence note",
    "corps_troops_1936-01-01": "id parent nation type name lat lon available source confidence note",
    "corps_troop_types_1936": "type arm moves men horses lorries guns gun tanks tank source confidence note",
    "air_units_1936-01-01": "id parent nation level role name commander base lat lon aircraft strength serviceable as_of supports source confidence note",
    "corps_troops_1940-05-10": "id parent nation type name lat lon available source confidence note",
    "corps_troop_types_1940": "type arm moves men horses lorries guns gun tanks tank companies source confidence note",
    "corps_troops_1938-10-01": "id parent nation type name lat lon available source confidence note",
    "corps_troop_types_1938": "type arm moves men horses lorries guns gun tanks tank source confidence note",
    "air_units_1938-10-01": "id parent nation level role name commander base lat lon aircraft strength serviceable as_of supports source confidence note",
    "air_moves": "id date lat lon place condition source",
    "battles": "id battle day until hours place lat lon radius_km side units holds losses_of dead wounded missing prisoners total tanks_out tanks_lost guns figures source confidence note",
    "positions": "unit part level job regiment battalion place lat lon facing width_km mission target target_lat target_lon prepared source confidence km_from_unit note",
    "battles_1940": "id battle day until hours place lat lon radius_km side units holds losses_of dead wounded missing prisoners total tanks_out tanks_lost guns figures source confidence note",
    "battles_1939-11-30": "id battle day until hours place lat lon radius_km side units holds losses_of dead wounded missing prisoners total tanks_out tanks_lost guns figures source confidence note",
    **{"positions_" + d: "unit part level job regiment battalion place lat lon facing width_km mission target target_lat target_lon prepared source confidence km_from_unit note" for d in ("1939-11-30", "1940-04-09", "1940-05-10")},
    **{"positions_forts" + d: "name units lat lon points class planned finished begun dummies guns state since source confidence note" for d in ("_1939-11-30", "_1940-04-09", "_1940-05-10")},
    "units_1936-01-01": "id parent nation level type name commander lat lon strength_pct available source confidence",
    "sectors_1939-09": "unit sector holder level from from_lat from_lon to to_lat to_lon km since until source confidence note",
    "positions_1936-01-01": "unit part level job regiment battalion place lat lon facing width_km mission target target_lat target_lon prepared source confidence km_from_unit note",
    "division_types_1936": "type nation name men horses trucks tanks guns at_guns battalions speed_km_day motorised armoured source",
    "raising": "id level name raised cover_name garrison lat lon parents police made_of step needs months source confidence note",
    "growth_1936_1939": "id nation step ordered ready months needs adds men officers ncos weapons out_of law source confidence note",
    "decisions": "id power what needs like month source confidence note",
    "air_raising_1936_1939": "id name role how day place lat lon aircraft out_of later id_1939 step needs months source confidence note",
    "reserves_1936-01-01": "id from nation wave type name lat lon days arms_pct source confidence note",
    "forts_years": "nation line section lat lon lat2 lon2 date class planned finished begun workers note source confidence",
    "officers": "nation date kind officers ncos men schools_a_year source confidence note",
    "mobilise": "nation start wave days divisions men_from source confidence note",
    "purge_effect": "from until staffs source confidence note",
    "purge_1937": "rank in_1936 shot died_in_prison suicides came_back victims source confidence note",
    "spain_armies": "side date men volunteers formations aircraft tanks guns source confidence note",
    "spain_aid": "to giver what from until men most_at_once aircraft tanks guns trucks cost needs source confidence note",
    "spain_contingents": "to giver unit kind formed months place lat lon men aircraft tanks guns equipment out_of becomes until needs source confidence note",
    "spain_divisions": "date side army corps unit kind place lat lon commander units men as_of source confidence note",
    "spain_brigades": "id side name kind formed place lat lon out_of men first_division division_1936 division_1937 division_1938 until becomes needs source confidence note",
    "spain_1936-07": "place lat lon unit parent kind side how day source confidence",
    "overseas_1936": "nation where men what source confidence note",
    **{"air_units_" + d: "id parent nation level role name commander base lat lon aircraft strength serviceable as_of supports source confidence note" for d in ("1940-04-09", "1940-05-10")},
    "tanks_1940-05-10": "unit parent nation name model number note source confidence",
    "measure": "date nation what kind value span source confidence note",
    "units_1938-10-01": "id parent nation level type name commander lat lon strength_pct available source confidence",
    "positions_1938-10-01": "unit part level job regiment battalion place lat lon facing width_km mission target target_lat target_lon prepared source confidence km_from_unit note",
    "positions_forts_1938-10-01": "name units lat lon points class planned finished begun dummies guns state since source confidence note",
    "division_types_1938": "type nation name men horses trucks tanks guns at_guns battalions speed_km_day motorised armoured source",
    "armies_1938": "nation peace_men service_months class trained war_men war_divisions days tanks aircraft source confidence note",
    "company_types_1938": "company_type nation status branch men weapons vehicles source establishment horses vehicles_all motorcycles equipment native_name establishment_source march assault typical",
    "company_layout_1938": "type company_type count role source",
    "armies_1936": "nation peace_men service_months class trained war_men war_divisions days tanks aircraft source confidence note",
    "positions_forts": "name units lat lon points class planned finished begun dummies guns facing state since source confidence note",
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
            if (p["level"] in ("division", "brigade")) != (r["level"] in PARTS) or LEVELS.index(p["level"]) > LEVELS.index(r["level"]):
                errors.append(f"{w}: a {r['level']} cannot stand under a {p['level']}")
        if r["level"] in ("division", "brigade") + PARTS:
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
            if (r["nation"], m.at(r["x"], r["y"])) in ABROAD or ("later" in r and r["available"] >= TAKEN.get((r["nation"], m.at(r["x"], r["y"])), "9")):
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
    for r in table("unit_changes", True):
        used.add(r["type"])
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
    for n, r in ctypes.items():
        if r["establishment"] and int(r["men"]) > int(r["establishment"]):
            errors.append(f"company type {n}: {r['men']} men fight, {r['establishment']} are in it")
        arms = sum(int(x.rsplit(":", 1)[1]) for x in r["weapons"].split(",") if ":" in x)
        if arms > int(r["men"]):
            errors.append(f"company type {n}: {arms} weapons for {r['men']} men")
        sources_known(r, keys, f"company type {n}")
    # What a company brings, to compare a layout with its division's totals.
    NAMES = {"37 mm Pak 36": "at_guns", "37 mm Bofors": "at_guns", "45 mm anti-tank guns": "at_guns"}
    brings = {}
    for n, r in ctypes.items():
        d = {"men": number(r, "men", f"company type {n}", 5, 600), "at_guns": 0, "guns": 0, "tanks": 0, "cars": 0}
        for k, v in re.findall(r"([^:,]+):(\d+)", r["weapons"]):
            if k in NAMES or re.search(r"(anti-tank|Böhler|FRC|Skoda) guns$|^50 mm Pak", k):
                d["at_guns"] += int(v)
            elif re.search(r"mm (field guns|howitzers|guns|mountain guns)$|pounder guns$", k):
                d["guns"] += int(v)
        d["cars" if r["branch"] == "ArmouredCar" else "tanks"] = sum(int(v) for k, v in re.findall(r"([^:,]+):(\d+)", r["vehicles"]) if not k.endswith("carrier"))
        brings[n] = d
    types.update({r["type"]: r for r in table("division_types_1936", True)})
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
        if not 0.3 <= share <= 1.02:
            errors.append(f"layout of {t}: {l['companies']:.0f} companies hold {share:.0%} of its men")
        if abs(l["tanks"] + l["cars"] - float(types[t]["tanks"])) < abs(l["tanks"] - float(types[t]["tanks"])):
            l["tanks"] += l["cars"]                     # the types count armoured cars where there is little heavier
        for k in ("tanks", "guns", "at_guns"):
            have, want = l[k], float(types[t][k])
            if abs(have - want) > max(6, 0.34 * want):
                errors.append(f"layout of {t}: {have:.0f} {k}, its type has {want:.0f}")

    check_battle(keys)
    check_structure(types, keys)
    check_commanders(keys)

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


ARMS = {"antiaircraft", "armour", "antitank", "artillery", "armoured_train", "engineer", "infantry", "reconnaissance"}
MOVES = {"motor", "tracks", "horse", "rail", "static"}
ROLES = {"command", "staff", "fighter", "heavy fighter", "night fighter", "dive bomber", "ground attack", "light bomber", "bomber", "heavy bomber", "long-range bomber",
         "torpedo bomber", "reconnaissance", "observation", "maritime reconnaissance", "flying boat", "naval", "mixed", "transport", "weather"}
# Aircraft on the day: nation, roles left out, lowest and highest accepted, and the figure we compare with, quoted from memory.
AIR_TOTALS = [
    ("Germany", {"transport"}, 3500, 4300, "the list itself; most histories give about 4,000 front-line aircraft"),
    ("Poland", set(), 380, 440, "about 400 with the army and the two brigades in most histories"),
    ("Slovakia", set(), 90, 160, "73 Letov Š-328 and some 80 Avia B-534 taken over in March 1939, less the losses against Hungary"),
    ("United Kingdom", set(), 1500, 2100, "about 1,900 first-line aircraft, a part of them overseas"),
    ("France", set(), 1200, 1900, "about 1,400 front-line aircraft in metropolitan France and North Africa"),
    ("Soviet Union", set(), 5500, 7500, "no total found for the western districts alone; the range is ours"),
    ("Italy", {"naval"}, 1200, 1700, "1,491 aircraft with the units on 30 June 1939 and 1,975 on 1 November, some 250 of them in Libya and most of 60 on ships"),
    ("Spain", set(), 600, 800, "about 1,000 aircraft in all, schools and depots with them"),
]


AIR_TOTALS_1936 = [
    ("Germany", set(), 450, 700, "no count of that day; thirteen groups and sixteen squadrons by their establishment"),
    ("Poland", set(), 380, 460, "squadrons of ten by their establishment"),
    ("France", set(), 650, 1000, "35 fighter squadrons of ten and the bombers; two thirds of 1,300 with the units"),
    ("United Kingdom", set(), 450, 620, "Royal Air Force 1939-45, I: 564 at home in 1934, some squadrons since sent to Egypt"),
    ("Czechoslovakia", set(), 350, 520, "from memory: about 500"),
    ("Soviet Union", set(), 1800, 3000, "two thirds of 63 brigades"),
    ("Italy", set(), 550, 850, "no count of that day found; the groups at home by their establishment, the best aircraft were in Africa"),
    ("Spain", set(), 280, 400, "13 squadrons of Breguets and 5 of Nieuports at twelve, and 131 naval aircraft of which 89 fit"),
]
AIR_TOTALS_1938 = [
    ("Germany", {"maritime reconnaissance"}, 2500, 3200, "3,194 aircraft in the autumn of 1938"),
    ("Czechoslovakia", {"transport"}, 520, 600, "253 fighters, 150 observation, 78 light and 48 heavy bombers, 47 reconnaissance on 25 September 1938"),
]


AIR_TOTALS_1940 = {"_1940-05-10": [
    ("Germany", {"transport"}, 3900, 4700, "Frieser, Blitzkrieg-Legende: 5,446 aircraft in all, 4,020 ready to fight; our list has transports and home defence apart"),
    ("France", {"transport"}, 1500, 2250, "count of 10 May: 1,368 in the first line, 2,176 with the units at home, with those in training"),
    ("United Kingdom", set(), 450, 560, "about 500 in France"),
    ("Belgium", set(), 150, 250, "about 180 in the squadrons"),
    ("Netherlands", set(), 120, 175, "125 to 145 ready to fight"),
], "_1940-04-09": [("Norway", set(), 50, 110, "from memory"), ("Denmark", set(), 45, 90, "from memory")]}
GUESTS = {"Germany": {"Norway", "Denmark"}, "United Kingdom": {"France", "Belgium"}, "France": {"Belgium", "Italy"}}


def in_own_land(m, r, w, before_war=False):
    """Position of a row of the files below: inside its nation or on the coast."""
    lon, lat = number(r, "lon", w, -25, 60), number(r, "lat", w, 33.5, 72)
    x, y = FWD.transform(lon, lat)
    ok = {r["nation"]} | SAME_LAND.get(r["nation"], set())
    if "supports" in r and r["as_of"] > "1940":
        ok |= GUESTS.get(r["nation"], set())
    if before_war:
        ok |= {a for a, w0, s0, e0, n0 in LAND_1936.get(r["nation"], ()) if w0 <= lon <= e0 and s0 <= lat <= n0}
    if not m.near(x, y, 4) & ok and (r["nation"], m.at(x, y)) not in ABROAD:
        errors.append(f"{w}: {lon} {lat} lies in {m.at(x, y)}")


COMPANIES = {}


def check_attached(m, units, day=""):
    """Corps troops and air forces: of 1939, or of the day before the war that is given."""
    year, day = day and "_" + day[:4], day and "_" + day
    keys = {r["key"] for r in table("sources")}
    by = {r["id"]: r for r in units}
    types, used = {}, set()
    COMPANIES.update({r["company_type"]: r for r in table("company_types", True)} if not COMPANIES else {})
    for r in table("corps_troop_types" + year, True):
        w = f"corps troop type {r['type']}"
        if r["type"] in types:
            errors.append(f"{w}: twice")
        types[r["type"]] = r
        if r["arm"] not in ARMS or r["moves"] not in MOVES or r["confidence"] not in CONFIDENCE:
            errors.append(f"{w}: arm {r['arm']!r}, moves {r['moves']!r}, confidence {r['confidence']!r}")
        for k, hi in (("men", 4000), ("horses", 3000), ("lorries", 600), ("guns", 60), ("tanks", 100)):
            number(r, k, w, 0, hi)
        made = {}
        for x in filter(None, r.get("companies", "").split(";")):
            n, _, c = x.rpartition(":")
            if n not in COMPANIES or not c.isdigit() or not 0 < int(c) <= 12:
                errors.append(f"{w}: companies {x!r}")
                continue
            q = COMPANIES[n]
            if not r["type"].startswith({"Germany": "German", "Poland": "Polish", "France": "French", "Soviet Union": "Soviet", "United Kingdom": "British", "Italy": "Italian", "Spain": "Spanish"}.get(q["nation"], "?")):
                errors.append(f"{w}: {n} is of {q['nation']}")
            for arm, text in (("tanks", q["vehicles"] if q["branch"] in ("Tank", "Tankette", "ArmouredCar") else ""), ("guns", ",".join(g for g in q["weapons"].split(",") if g[:1].isdigit() and "mm mortars" not in g))):
                made[arm] = made.get(arm, 0) + int(c) * sum(int(g.rsplit(":", 1)[1]) for g in text.split(",") if g)
        for arm in ("tanks", "guns") if made and r["arm"] != "armoured_train" and "nearest" not in r["note"] else ():
            if abs(made.get(arm, 0) - int(r[arm])) > max(6, int(r[arm]) // 4):
                errors.append(f"{w}: its companies bring {made.get(arm, 0)} {arm}, it has {r[arm]}")
        if (r["guns"] != "0") != bool(r["gun"]) or (r["tanks"] != "0") != bool(r["tank"]):
            errors.append(f"{w}: guns or tanks without a name, or a name without a number")
        sources_known(r, keys, w)
    seen, sums = set(), {}
    for r in table("corps_troops" + day, True):
        w = f"corps troops {r['id']} ({r['name']})"
        p, t = by.get(r["parent"]), types.get(r["type"])
        if r["id"] in seen or r["id"] in by:
            errors.append(f"{w}: twice")
        seen.add(r["id"])
        used.add(r["type"])
        if not p or p["nation"] != r["nation"] or p["level"] in ("division", "brigade"):
            errors.append(f"{w}: parent {r['parent']!r} is no corps, army or front of {r['nation']}")
        elif not day and (r["lat"], r["lon"]) != (p["lat"], p["lon"]):
            notes.append(f"{w}: not at its parent's headquarters")
        if not t:
            errors.append(f"{w}: type {r['type']!r} is not in corps_troop_types.tsv")
        else:
            n = sums.setdefault(r["nation"], [0, 0, 0, 0])
            for i, v in enumerate((1, float(t["men"]), float(t["guns"]), float(t["tanks"]))):
                n[i] += v
        if r["confidence"] not in CONFIDENCE:
            errors.append(f"{w}: confidence {r['confidence']!r}")
        date(r, "available", w)
        sources_known(r, keys, w)
        in_own_land(m, r, w, bool(day))
    for t in sorted(set(types) - used) if used else ():
        errors.append(f"corps troop type {t}: nothing uses it")
    for n, v in sums.items():
        print((day[1:] + " " if day else "") + "corps troops of %-13s %4d units %7.0f men %5.0f guns %4.0f tanks" % (n, *v))

    air = table("air_units" + day, True)
    byair = {}
    for r in air:
        w = f"air unit {r['id']} ({r['name']})"
        if r["id"] in byair or r["id"] in by:
            errors.append(f"{w}: twice")
        byair[r["id"]] = r
    for r in air:
        w = f"air unit {r['id']} ({r['name']})"
        p = byair.get(r["parent"])
        if r["parent"] and (not p or p["level"] != "command" or p["nation"] != r["nation"]) or (not r["parent"] and r["level"] != "command"):
            errors.append(f"{w}: parent {r['parent']!r}")
        if r["level"] not in ("command", "unit") or r["role"] not in ROLES or r["confidence"] not in CONFIDENCE:
            errors.append(f"{w}: level {r['level']!r}, role {r['role']!r}, confidence {r['confidence']!r}")
        if r["level"] == "unit" and r["role"] != "staff":
            if day > "_1940" and not r["strength"]:
                continue
            n = number(r, "strength", w, *((0, 100) if r["id"] != "ger_l40_h" else (0, 400)) if day > "_1940" else (3, 100))
            if r["serviceable"] and number(r, "serviceable", w, 0, 90) > n:
                errors.append(f"{w}: more aircraft ready than there are")
            if not r["aircraft"]:
                notes.append(f"{w}: no aircraft type")
        if r["supports"] and (r["supports"] not in by or by[r["supports"]]["nation"] != r["nation"]):
            errors.append(f"{w}: supports {r['supports']!r}")
        date(r, "as_of", w)
        sources_known(r, keys, w)
        in_own_land(m, r, w, bool(day))
    for r in () if day else table("air_moves", True):
        w = f"air_moves.tsv, {r['id']} on {r['date']}"
        if r["id"] not in byair:
            errors.append(f"{w}: no such unit")
        date(r, "date", w)
        if not m.near(*FWD.transform(number(r, "lon", w, -25, 60), number(r, "lat", w, 34, 72))) - {"sea"}:
            errors.append(f"{w}: in the sea")
        sources_known(r, keys, w)
    for nation, out, low, high, why in AIR_TOTALS_1940[day] if day in AIR_TOTALS_1940 else AIR_TOTALS_1936 if year == "_1936" else AIR_TOTALS_1938 if year else AIR_TOTALS if air else ():
        l = [r for r in air if r["nation"] == nation and r["level"] == "unit" and r["role"] not in out and r["strength"]]
        n = sum(int(r["strength"]) for r in l)
        print(f"{day[1:]} {nation}: {n} aircraft in {len(l)} units (published: {why})")
        if not low <= n <= high:
            errors.append(f"{nation}: {n} aircraft, expected {low} to {high}")
    return air


def check_tanks(units):
    """The tanks of 10 May 1940 unit by unit, and the sums the war is measured by."""
    keys, by, sums, seen = {r["key"] for r in table("sources")}, {r["id"]: r for r in units}, {}, set()
    for r in table("tanks_1940-05-10"):
        w = f"tanks of 1940, {r['unit']} {r['model']}"
        sources_known(r, keys, w)
        words(r, w, confidence=" ".join(CONFIDENCE))
        n = number(r, "number", w, 1, 300)
        if (r["unit"], r["model"]) in seen:
            errors.append(f"{w}: twice")
        seen.add((r["unit"], r["model"]))
        if (by.get(r["unit"]) or by.get(r["parent"]) or {}).get("nation") != r["nation"]:
            errors.append(f"{w}: neither the unit nor its parent {r['parent']!r} is in units_1940-05-10.tsv")
        sums[r["nation"]] = sums.get(r["nation"], 0) + n
    for r in table("measure"):
        w = f"measure {r['date']} {r['nation']} {r['what']} {r['kind']}"
        date(r, "date", w), number(r, "value", w, 0, 2e7), span(r, "span", w, 2e7), sources_known(r, keys, w)
        words(r, w, confidence=" ".join(CONFIDENCE))
        if (r["date"], r["nation"], r["what"], r["kind"]) in seen:
            errors.append(f"{w}: twice")
        seen.add((r["date"], r["nation"], r["what"], r["kind"]))
        if r["date"] == "1940-05-10" and r["what"] == "tanks" and r["kind"] == "field" and abs(sums.get(r["nation"], 0) - float(r["value"])) > 0.12 * float(r["value"]):
            errors.append(f"{w}: {r['value']}, the units have {sums.get(r['nation'], 0):.0f}")
    print("tanks on 10 May 1940:", ", ".join(f"{n} {v:.0f}" for n, v in sums.items()))


COLOUR = {"Germany": (45, 55, 45), "Poland": (190, 20, 30), "Soviet Union": (150, 0, 0), "France": (20, 50, 160), "United Kingdom": (150, 90, 20)}


def check_changes(units):
    """What became of the units: ids, dates and types; no unit may change after it has ended. Returns the day each one ended."""
    keys, types = {r["key"] for r in table("sources")}, {r["type"]: r for r in table("division_types")}
    by, over = {r["id"]: r for r in units}, {}
    for r in sorted(table("unit_changes", True), key=lambda r: r["date"]):
        w = f"unit_changes.tsv, {r['id']} on {r['date']}"
        if r["needs"]:
            what, _, who = r["needs"].partition(" ")
            if what not in ("fallen", "invaded", "peace", "lost") or not who or (what == "lost" and set(who.split()) - {u["id"] for u in table("units") + table("units_later", True)}) or (what != "lost" and who not in {u["nation"] for u in table("units")}):
                errors.append(f"{w}: needs {r['needs']!r}")
        u = by.get(r["id"])
        if not u:
            errors.append(f"{w}: no such unit")
            continue
        date(r, "date", w)
        if not "1939-09-01" <= r["date"] <= "1941-06-22":
            errors.append(f"{w}: outside the time of this file")
        if r["change"] not in CHANGES:
            errors.append(f"{w}: change {r['change']!r}")
        if r["confidence"] not in CONFIDENCE:
            errors.append(f"{w}: confidence {r['confidence']!r}")
        sources_known(r, keys, w)
        if r["id"] in over:
            errors.append(f"{w}: it ended on {over[r['id']]}")
        if "later" in u and u["available"] > r["date"]:
            errors.append(f"{w}: it is only ready on {u['available']}")
        if (r["change"] == "into") != bool(r["into"]):
            errors.append(f"{w}: 'into' and the units it becomes go together")
        for i in r["into"].split():
            if i not in by:
                errors.append(f"{w}: no unit {i}")
            elif by[i].get("available") and by[i]["available"] < r["date"] and "later" in by[i] and r["change"] == "into":
                notes.append(f"{w}: {i} was ready before, on {by[i]['available']}")
        if r["change"] == "convert":
            t = types.get(r["type"])
            if not t or t["nation"] != u["nation"]:
                errors.append(f"{w}: type {r['type']!r}")
        if r["change"] in ("rename", "convert") and not r["name"]:
            errors.append(f"{w}: no name")
        if r["ready"] and r["ready"] < r["date"]:
            errors.append(f"{w}: ready before it changed")
        if r["change"] in ("into", "disband"):
            over[r["id"]] = r["date"]
    return over


def check_rebuilt(units):
    """Units formed only because others were lost: the ids exist, and a new one is ready on the day this table names."""
    keys, types = {r["key"] for r in table("sources")}, {r["type"] for r in table("division_types")}
    by = {r["id"]: r for r in units}
    for r in table("rebuilt"):
        w = f"rebuilt.tsv, {r['id']}"
        date(r, "date", w)
        words(r, w, when="lost invaded", confidence=" ".join(CONFIDENCE))
        sources_known(r, keys, w)
        for i in [r["id"], *r["made_of"].split()]:
            if i not in by:
                errors.append(f"{w}: no unit {i}")
        if (r["when"] == "lost") != bool(r["made_of"]):
            errors.append(f"{w}: 'lost' and the units it is made of go together")
        if r["becomes"] and r["becomes"] not in types:
            errors.append(f"{w}: type {r['becomes']!r}")
        if not r["becomes"] and r["id"] in by and by[r["id"]].get("available") != r["date"]:
            errors.append(f"{w}: units_later.tsv has it on {by[r['id']].get('available')}")


def check_day(m, day, known, over):
    """The map of one day: the same ids as units.tsv and units_later.tsv; only staffs and parts of a division may be new."""
    keys, types = {r["key"] for r in table("sources")}, {r["type"]: r for r in table("division_types")}
    rows, by = table("units_" + day), {r["id"]: r for r in known}
    here = {}
    for r in rows:
        w = f"{day}, {r['id']} ({r['name']})"
        r["x"] = None
        if r["id"] in here:
            errors.append(f"{w}: twice")
        here[r["id"]] = r
        k = by.get(r["id"])
        if k and (k["nation"], k["level"]) != (r["nation"], r["level"]):
            errors.append(f"{w}: {k['nation']}, {k['level']} in the other files")
        if not k and r["level"] == "division":
            errors.append(f"{w}: a division that units.tsv and units_later.tsv do not know")
        if over.get(r["id"], "9") <= day:
            errors.append(f"{w}: it ended on {over[r['id']]}")
        if r["level"] not in LEVELS or r["confidence"] not in CONFIDENCE:
            errors.append(f"{w}: level {r['level']!r}, confidence {r['confidence']!r}")
        sources_known(r, keys, w)
        if r["level"] in ("division", "brigade") + PARTS:
            t = types.get(r["type"])
            if not t or t["nation"] != r["nation"]:
                errors.append(f"{w}: type {r['type']!r}")
            number(r, "strength_pct", w, 1, 160)
            date(r, "available", w)
        r["x"], r["y"] = FWD.transform(number(r, "lon", w, -25, 60), number(r, "lat", w, 34, 72))
        land, ok = m.at(r["x"], r["y"]), {r["nation"]} | SAME_LAND.get(r["nation"], set())
        ok |= {b for (a, b), d in TAKEN.items() if a == r["nation"] and d <= day}
        if land not in ok and not (land == "sea" and m.near(r["x"], r["y"], 2) & ok):
            errors.append(f"{w}: lies in {land}")
    for r in rows:
        p = here.get(r["parent"])
        if r["parent"] and not p:
            errors.append(f"{day}, {r['id']}: parent {r['parent']!r} is not in the file")
        elif p and (p["nation"] != r["nation"] and p["level"] in ("division", "brigade") or LEVELS.index(p["level"]) > LEVELS.index(r["level"])):
            errors.append(f"{day}, {r['id']}: cannot stand under {p['id']}")
    low = [r for r in rows if r["level"] in ("division", "brigade")]
    for i, a in enumerate(low):
        for b in low[i + 1:]:
            if math.hypot(a["x"] - b["x"], a["y"] - b["y"]) < 1000 * CLOSEST_KM:
                errors.append(f"{day}: {a['id']} and {b['id']} stand on one spot")
    for r in known:
        if r["nation"] in DAYS[day] and r["level"] == "division" and r["id"] not in here and r["available"] <= day < over.get(r["id"], "9"):
            errors.append(f"{day}: {r['id']} ({r['name']}) existed and is not in the file")
    n = {}
    for r in rows:
        if r["level"] == "division":
            n[r["nation"]] = n.get(r["nation"], 0) + 1
    print(f"{day}: {len(rows)} rows; divisions: " + ", ".join(f"{k} {v}" for k, v in sorted(n.items(), key=lambda q: -q[1])))
    return rows


# The borders of 1936 on the map of 1939: whose land it was then, and in which box (west, south, east, north).
LAND_1936 = {
    "Austria": [("Germany", 9.5, 46.3, 17.2, 49.1)],
    "Czechoslovakia": [("Germany", 12, 48.5, 19, 51.1), ("Slovakia", 16.8, 47.7, 22.6, 49.7), ("Hungary", 17, 47.7, 24.6, 49.1), ("Poland", 18.3, 49.4, 18.9, 50)],
    "Lithuania": [("Germany", 20.9, 55.2, 22, 55.95)],
}


def check_peace(m, day="1936-01-01"):
    """The start of 1936 and the autumn of 1938: files of their own, with their own types and on the borders of 1936."""
    year = day[:4]
    keys, types = {r["key"] for r in table("sources")}, {}
    for r in table("division_types_" + year):
        w = f"{year}, type {r['type']}"
        if (r["type"], r["nation"]) in types:
            errors.append(f"{w}: twice")
        types[r["type"], r["nation"]] = r
        for k, high in (("men", 36000), ("horses", 9000), ("trucks", 3000), ("tanks", 600), ("guns", 130), ("at_guns", 80), ("battalions", 20), ("speed_km_day", 160), ("motorised", 1), ("armoured", 1)):
            number(r, k, w, 1 if k in ("men", "battalions", "speed_km_day") else 0, high)
        sources_known(r, keys, w)
    rows, here, count = table("units_" + day), {}, {}
    for r in rows:
        w = f"{year}, {r['id']} ({r['name']})"
        if r["id"] in here:
            errors.append(f"{w}: twice")
        here[r["id"]] = r
        if r["level"] not in LEVELS or r["confidence"] not in CONFIDENCE:
            errors.append(f"{w}: level {r['level']!r}, confidence {r['confidence']!r}")
        sources_known(r, keys, w)
        if r["level"] in ("division", "brigade") + PARTS:
            if (r["type"], r["nation"]) not in types:
                errors.append(f"{w}: type {r['type']!r}")
            number(r, "strength_pct", w, 1, 160)
            date(r, "available", w)
            c = count.setdefault(r["nation"], {})
            c[r["level"]] = c.get(r["level"], 0) + 1
        lon, lat = number(r, "lon", w, -30, 60), number(r, "lat", w, 25, 72)
        r["x"], r["y"] = FWD.transform(lon, lat)
        land = m.at(r["x"], r["y"])
        ok = {r["nation"]} | SAME_LAND.get(r["nation"], set()) | {a for a, w0, s0, e0, n0 in LAND_1936.get(r["nation"], ()) if w0 <= lon <= e0 and s0 <= lat <= n0}
        if land not in ok and not (land == "sea" and m.near(r["x"], r["y"], 3) & ok):
            errors.append(f"{w}: lies in {land}")
    low = [r for r in rows if r["level"] in ("division", "brigade")]
    for i, a in enumerate(low):
        p = here.get(a["parent"])
        if a["parent"] and not p or p and (p["nation"] != a["nation"] or LEVELS.index(p["level"]) > LEVELS.index(a["level"])):
            errors.append(f"{year}, {a['id']}: cannot stand under {a['parent']!r}")
        for b in low[i + 1:]:
            if math.hypot(a["x"] - b["x"], a["y"] - b["y"]) < 1000 * CLOSEST_KM:
                errors.append(f"{year}: {a['id']} and {b['id']} stand on one spot")
    check_positions(rows, keys, day)
    men = {}
    for r in low:
        if (r["type"], r["nation"]) in types:
            men[r["nation"]] = men.get(r["nation"], 0) + float(types[r["type"], r["nation"]]["men"]) * float(r["strength_pct"]) / 100
    for r in table("armies_" + year):
        w = f"{year}, army of {r['nation']}"
        if r["nation"] not in count:
            errors.append(f"{w}: it has no units")
        v = {k: span(r, k, w, high) for k, high in (("peace_men", 2e6), ("service_months", 60), ("class", 1.6e6), ("trained", 1e7), ("war_men", 1e7), ("war_divisions", 200), ("days", 200), ("tanks", 12000), ("aircraft", 7000))}
        words(r, w, confidence=" ".join(CONFIDENCE))
        sources_known(r, keys, w)
        most = "peace_men" if year == "1936" else "war_men"
        if v[most] and men.get(r["nation"], 0) > v[most][1]:
            errors.append(f"{w}: {men[r['nation']]:.0f} men in its divisions and brigades, the whole army is {r[most]}")
        if v["peace_men"] and v["war_men"] and v["war_men"][1] < v["peace_men"][0]:
            errors.append(f"{w}: smaller at war than in peace")
    for r in table("overseas_" + year, optional=True):
        w = f"{year}, {r['nation']} overseas, {r['where']}"
        span(r, "men", w)
        words(r, w, confidence=" ".join(CONFIDENCE))
        sources_known(r, keys, w)
    for r in table("spain_1936-07") if year == "1936" else ():
        w = f"Spain in July 1936, {r['place']}"
        date(r, "day", w)
        words(r, w, kind="infantry cavalry artillery engineers tanks air navy school police africa", side="government rebels", confidence=" ".join(CONFIDENCE))
        sources_known(r, keys, w)
        x, y = FWD.transform(number(r, "lon", w, -19, 5), number(r, "lat", w, 27, 44))
        if m.at(x, y) != "off the map" and not m.near(x, y, 3) & {"Spain"}:
            errors.append(f"{w}: lies in {m.at(x, y)}")
    print(year + ": " + "; ".join(f"{n} {c.get('division', 0)} div {c.get('brigade', 0)} bde {men[n] / 1000:.0f}k" for n, c in count.items()))
    return rows


def check_companies_1938():
    """The Czechoslovak companies of 1938: known weapons and vehicles, and as many of them as their divisions have."""
    keys, arms, cars = ({r[k] for r in table(n)} for n, k in (("sources", "key"), ("weapons", "name"), ("vehicles", "name")))
    kinds, have = {r["company_type"]: r for r in table("company_types_1938")}, {}
    for r in kinds.values():
        w = f"1938, {r['company_type']}"
        sources_known(r, keys, w)
        for column, known in (("weapons", arms), ("vehicles", cars)):
            for p in filter(None, r[column].split(",")):
                if p.rsplit(":", 1)[0] not in known:
                    errors.append(f"{w}: no {p!r} in {column}.tsv")
        if number(r, "men", w, 1, 400) > number(r, "establishment", w, 1, 500):
            errors.append(f"{w}: more men in battle than on paper")
    for r in table("company_layout_1938"):
        c = kinds.get(r["company_type"])
        if not c:
            errors.append(f"1938, {r['type']}: no company {r['company_type']!r}")
            continue
        n = have.setdefault(r["type"], {"men": 0, "guns": 0, "at_guns": 0, "tanks": 0, "horses": 0})
        n["men"] += int(r["count"]) * int(c["establishment"])
        n["horses"] += int(r["count"]) * int(c["horses"])
        for p in filter(None, (c["weapons"] + "," + c["vehicles"]).split(",")):
            a, k = p.rsplit(":", 1)
            for column, rule in (("guns", "field guns|howitzers"), ("at_guns", "Skoda guns"), ("tanks", "LT vz")):
                n[column] += int(r["count"]) * int(k) if re.search(rule, a) else 0
    for r in table("division_types_1938"):
        n = have.get(r["type"])
        if not n:
            continue
        for k in ("guns", "at_guns", "tanks"):
            if abs(n[k] - float(r[k])) > max(2, 0.12 * float(r[k])):
                errors.append(f"1938, {r['type']}: {n[k]} {k} in its companies, {r[k]} in its type")
        if not 0.5 * float(r["men"]) < n["men"] < float(r["men"]):
            errors.append(f"1938, {r['type']}: {n['men']} men in its companies of {r['men']}")


# The words a cause may use: the rows of data/states (acts, offers, questions, powers) and of decisions.tsv. Where data/states is not in the tree, the words it had on 22 December 2026.
def states():
    folder = os.path.join(DATA, "..", "states", "")
    first = lambda name: [l.split("\t")[0] for l in open(folder + name + ".tsv", encoding="utf-8").read().split("\n")[1:] if l and l[0] != "#" and not l.startswith("id\t")]
    if os.path.exists(folder + "acts.tsv"):
        offers = [l.split("\t") for l in open(folder + "offers.tsv", encoding="utf-8").read().split("\n") if l and l[0] != "#"]
        return first("acts") + [r[offers[0].index("id")] for r in offers[1:] if "id" in offers[0]], first("questions"), first("powers"), True
    return ("chamber rhineland ethiopia rising legion romehelps moscowhelps frenchprogramme britishprogramme neutrality axis purge austria mayalarm sudetenland teschen award prague ruthenia memel guarantee guarantee2 guaranteefr "
            "guaranteero guaranteegr albania danzig moscow moscow2 polandeast bases karelia norway west italyenters baltics bessarabia transylvania dobruja greece balkans soviet pactberlin alliance").split(), (
            "rhineland austria sudetenland teschen southslovakia prague ruthenia memel danzig albania polandeast estonia latvia lithuania karelia baltics bessarabia transylvania dobruja").split(), (
            "DE FR GB IT SU PL CZ AT BE NL LU DK NO SE FI EE LV LT RO HU YU BG GR TR CH AL SK ES").split(), False


ACTS, QUESTIONS, POWERS, STATES = states()


def causes(text, where):
    acts = ACTS + [r["id"] for r in table("decisions")]
    for w in filter(None, text.split(",")):
        word, colon, of = w.lstrip("!").partition(":")
        a, _, b = of.partition("-")
        if not colon:
            ok = word in acts
        elif word in ("open", "tried", "settled", "held", "fought", "dropped"):
            ok = of in QUESTIONS
        elif word in ("war", "word"):
            ok = a in POWERS and (b in POWERS or word == "war" and not b)
        elif word in ("beaten", "losing", "broken", "short"):
            ok = of in POWERS
        elif word in ("level", "lost"):
            ok = a in POWERS and b.isdigit()
        elif word == "from":
            ok = re.fullmatch(r"19\d\d-\d\d-\d\d", of) and of >= "1936"
        else:
            ok = False
        if not ok:
            errors.append(f"{where}: nobody knows the fact {w!r}")


def check_reserves(units36):
    keys, stand, types, seen = {r["key"] for r in table("sources")}, {r["id"]: r for r in units36}, {r["type"] for r in table("division_types_1936")}, set()
    rows = table("reserves_1936-01-01")
    for r in rows:
        w = f"reserves of 1936, {r['id']}"
        words(r, w, wave="1 2 3", confidence=" ".join(CONFIDENCE))
        sources_known(r, keys, w)
        span(r, "days", w, 90), number(r, "arms_pct", w, 5, 100), number(r, "lat", w, 25, 72), number(r, "lon", w, -30, 66)
        if r["from"] not in stand or stand[r["from"]]["nation"] != r["nation"]:
            errors.append(f"{w}: raised by {r['from']!r}, which does not stand in 1936")
        if r["type"] not in types:
            errors.append(f"{w}: no type {r['type']!r}")
        if r["id"] in seen or r["id"] in stand:
            errors.append(f"{w}: twice")
        seen.add(r["id"])
    print(f"reserves of 1936: {len(rows)}")


def check_air_raising(m):
    keys, steps = {r["key"] for r in table("sources")}, {r["id"] for r in table("growth_1936_1939")}
    then, now, seen, to = {r["id"] for r in table("air_units_1936-01-01")}, {r["id"] for r in table("air_units")}, set(), set()
    rows = table("air_raising_1936_1939")
    for r in rows:
        w = f"air raising, {r['id']}"
        date(r, "day", w), number(r, "months", w, 0, 24), number(r, "lat", w, 46, 56), number(r, "lon", w, 5, 23)
        words(r, w, how="stood new;out of".replace(";", " "), confidence=" ".join(CONFIDENCE)) if r["how"] != "out of" else words(r, w, confidence=" ".join(CONFIDENCE))
        sources_known(r, keys, w), causes(r["needs"], w)
        if r["step"] not in steps:
            errors.append(f"{w}: no step {r['step']!r}")
        if r["id"] in seen:
            errors.append(f"{w}: twice")
        seen.add(r["id"])
        if (r["how"] == "stood") != (r["id"] in then) and r["day"] < "1936":
            errors.append(f"{w}: stood on 1 January 1936, but is not in air_units_1936-01-01.tsv" if r["how"] == "stood" else f"{w}: {r['how']}, but was there")
        if r["id_1939"]:
            if r["id_1939"] not in now:
                errors.append(f"{w}: no {r['id_1939']} in air_units.tsv")
            if r["id_1939"] in to:
                errors.append(f"{w}: two units become {r['id_1939']}")
            to.add(r["id_1939"])
    print(f"air raising: {len(rows)} units, {len(to)} of them in the air force of 1939")


def check_growth(units, units36):
    """How the armies grew from 1936 to 1939."""
    keys = {r["key"] for r in table("sources")}
    lands = {r["nation"] for r in units36} | {"Slovakia"}
    for r in table("decisions"):
        w = f"decision {r['id']}"
        words(r, w, power=" ".join(POWERS), confidence=" ".join(CONFIDENCE))
        sources_known(r, keys, w), causes(r["needs"], w), causes(r["like"], w)
        if not re.fullmatch(r"19(3[6-9])-(0[1-9]|1[0-2])", r["month"]) or r["id"] in ACTS and not STATES:
            errors.append(f"{w}: month {r['month']!r}, or the act is there already")
    steps = {r["id"]: r for r in table("growth_1936_1939")}
    if len(steps) != len(table("growth_1936_1939")):
        errors.append("growth: an id is there twice")
    rows = table("raising")
    known = {r["id"] for r in rows} | {r["id"] for r in units} | {r["id"] for r in units36} | {f"ger_rw{i}" for i in range(1, 8)} | {f"ger_rwc{i}" for i in range(1, 4)}
    day = {r["id"]: r["raised"] for r in rows}
    want = {r["id"] for r in units if r["nation"] == "Germany" and r["level"] == "division" and "later" not in r and r["id"] != "ger_pzkempf"}
    want |= {r["id"] for r in units if r["level"] in ("division", "brigade", "regiment") and "later" not in r} - {r["id"] for r in units36} - {r["id"] for r in units if r["nation"] == "Germany"}
    for r in rows:
        w = f"raising {r['id']}"
        causes(r["needs"], w)
        number(r, "months", w, 0, 48) if r["months"] else None
        if r["step"] and r["step"] not in steps:
            errors.append(f"{w}: no step {r['step']!r}")
        date(r, "raised", w)
        words(r, w, level="division brigade regiment", police="0 1", confidence=" ".join(CONFIDENCE))
        sources_known(r, keys, w)
        if r["lat"] or r["lon"]:
            number(r, "lat", w, *((46, 56) if r["id"].startswith("ger_") else (25, 72))), number(r, "lon", w, *((5, 23) if r["id"].startswith("ger_") else (-30, 66)))
        for p in filter(None, r["parents"].split(",")):
            if p not in known:
                errors.append(f"{w}: parent {p!r} is not known")
            elif day.get(p, "") > r["raised"]:
                errors.append(f"{w}: raised before its parent {p}")
    if want - set(day):
        errors.append(f"raising: no row for {', '.join(sorted(want - set(day)))}")
    grow = table("growth_1936_1939")
    for r in grow:
        w = f"growth, {r['nation']}: {r['step']}"
        causes(r["needs"], w)
        if not r["needs"] and r["ordered"] >= "1936":
            errors.append(f"{w}: ordered after the start and needs nothing")
        a, b, m = date(r, "ordered", w), date(r, "ready", w), span(r, "months", w, 150)
        if a and b and m and abs((b - a).days / 30.4 - m[0]) > 1.2:
            errors.append(f"{w}: {(b - a).days / 30.4:.1f} months between its dates, the file says {r['months']}")
        for k in ("men", "officers", "ncos"):
            span(r, k, w, 5e6) if re.match(r"[\d-]*$", r[k]) else None
        if r["nation"] not in lands:
            errors.append(f"{w}: no such nation in 1936")
        words(r, w, confidence=" ".join(CONFIDENCE))
        sources_known(r, keys, w)
    works, last = table("forts_years"), {}
    for r in works:
        w = f"works by year, {r['line']}, {r['section']} {r['date']}"
        date(r, "date", w)
        words(r, w, **{"class": "field heavy coast great small light oldfort"}, confidence=" ".join(CONFIDENCE))
        v = {k: span(r, k, w, 1e6) for k in ("planned", "finished", "begun", "workers")}
        if v["planned"] and v["finished"] and v["finished"][0] > v["planned"][1]:
            errors.append(f"{w}: more finished than planned")
        for k in ("lat", "lat2"):
            number(r, k, w, 40, 62)
        for k in ("lon", "lon2"):
            number(r, k, w, 0, 32)
        sources_known(r, keys, w)
        k = r["line"], r["section"], r["class"]
        if v["finished"]:
            if k in last and last[k][0] < r["date"] and last[k][1] > v["finished"][1]:
                errors.append(f"{w}: fewer finished than on {last[k][0]}")
            last[k] = r["date"], v["finished"][0]
    for name, spans in (("officers", (("officers", 5e5), ("ncos", 5e5), ("men", 6e6), ("schools_a_year", 1.2e5))), ("mobilise", (("days", 400), ("divisions", 130)))):
        for r in table(name):
            w = f"{name}, {r['nation']} {r.get('date', r.get('start'))}"
            date(r, "date" if name == "officers" else "start", w)
            for k, high in spans:
                span(r, k, w, high)
            if r["nation"] not in lands:
                errors.append(f"{w}: no such nation in 1936")
            words(r, w, confidence=" ".join(CONFIDENCE))
            sources_known(r, keys, w)
    for r in table("spain_armies") + table("spain_aid"):
        w = f"Spain, {r.get('side', r.get('giver'))} {r.get('date', r.get('what'))}"
        for k in ("date", "from", "until"):
            date(r, k, w) if k in r else None
        for k in ("men", "volunteers", "most_at_once", "aircraft", "tanks", "guns", "trucks"):
            span(r, k, w) if k in r else None
        words(r, w, confidence=" ".join(CONFIDENCE), **({"side": "government rebels"} if "side" in r else {"to": "government rebels"}))
        sources_known(r, keys, w)
    for r in table("spain_aid") + table("spain_contingents"):
        causes(r["needs"], f"Spain, {r['giver']}") if r["needs"] else errors.append(f"Spain, {r['giver']}: help without a cause")
    for r in table("spain_contingents"):
        w = f"Spain, {r['giver']}, {r['unit']}"
        day, until = date(r, "formed", w), date(r, "until", w) if r["until"] else None
        months, _ = number(r, "months", w, 0, 32), [span(r, k, w, 13000) for k in ("men", "aircraft", "tanks", "guns")]
        if day and abs((day - datetime.date(1936, 7, 18)).days / 30.4 - months) > 0.6 or day and until and until < day:
            errors.append(f"{w}: formed {r['formed']}, {r['months']} months after the rising, until {r['until']}")
        number(r, "lat", w, 35, 44), number(r, "lon", w, -10, 5)
        words(r, w, to="government rebels", confidence=" ".join(CONFIDENCE))
        sources_known(r, keys, w)
    last = ""
    for r in table("purge_effect"):
        w = f"purge_effect {r['from']}"
        date(r, "from", w), date(r, "until", w), number(r, "staffs", w, 0, 100), sources_known(r, keys, w)
        if not last < r["from"] < r["until"]:
            errors.append(f"{w}: the days do not follow one another")
        last = r["until"]
    for r in table("purge_1937"):
        if sum(float(r[k]) for k in ("shot", "died_in_prison", "suicides", "came_back")) != float(r["victims"]):
            errors.append(f"purge, {r['rank']}: {r['victims']} victims are not the sum")
    print(f"growth: {len(rows)} rows of raising, {len(grow)} steps, {len(works)} of works by year")


def check_spain(keys):
    """The brigades of the civil war against the divisions at the turn of each year, both ways.

    The columns before Madrid became brigades by number between 26 November and the middle of January, so a month is given.
    """
    brigades, held, sides = {}, {}, collections.Counter()
    for r in table("spain_brigades"):
        w = f"Spain, {r['id']}"
        if r["id"] in brigades:
            errors.append(f"{w}: twice")
        brigades[r["id"]] = r
        day, until = date(r, "formed", w), date(r, "until", w) if r["until"] else None
        if day and not datetime.date(1936, 7, 18) <= day <= (until or datetime.date(1939, 3, 31)):
            errors.append(f"{w}: formed {r['formed']}, until {r['until']}")
        number(r, "lat", w, 35, 44), number(r, "lon", w, -10, 5)
        words(r, w, side="government rebels", confidence=" ".join(CONFIDENCE))
        sources_known(r, keys, w), causes(r["needs"], w)
    divisions = table("spain_divisions")
    for r in divisions:
        w = f"Spain, {r['date']}, {r['side']}, {r['unit']}"
        day, year = date(r, "date", w), r["date"][:4]
        number(r, "lat", w, 35, 44), number(r, "lon", w, -10, 5)
        words(r, w, side="government rebels", confidence=" ".join(CONFIDENCE))
        sources_known(r, keys, w)
        if r["men"]:
            number(r, "men", w, 1000, 60000)
        if r["as_of"] and date(r, "as_of", w) > day:
            errors.append(f"{w}: told after the day")
        sides[(year, r["side"])] += 1
        if (r["date"], r["side"], r["unit"]) in held:
            errors.append(f"{w}: twice")
        held[(r["date"], r["side"], r["unit"])] = None
        for name in r["units"].split(",") if r["side"] == "government" and r["kind"] == "division" else ():
            b = brigades.get("gov_" + name.lower())
            if not b:
                errors.append(f"{w}: no brigade {name}") if name[:1].isdigit() and " " not in name else None
            elif not b["formed"] <= str(day + datetime.timedelta(31)) or r["date"] >= (b["until"] or "9") or b["division_" + year] != re.match(r"\d*", r["unit"])[0]:
                errors.append(f"{w}: brigade {name} was formed {b['formed']}, ended {b['until']}, and is with {b['division_' + year] or 'none'}")
    for k, b in brigades.items():
        for year in ("1936", "1937", "1938"):
            n = b["division_" + year]
            r = n and next((r for r in divisions if r["date"][:4] == year and r["side"] == b["side"] and re.match(n + r"\D", r["unit"])), None)
            if n and (not r or b["name"].split()[0].rstrip("stndrh") not in r["units"].split(",")):
                errors.append(f"Spain, {k}: not among the brigades of the {n} at the end of {year}")
    print("Spain: " + ", ".join(f"{y} {s} {n}" for (y, s), n in sorted(sides.items())) + f" formations at the turn of the year, {len(brigades)} brigades")


def check_ships(m):
    keys = {r["key"] for r in table("sources")}
    for r in table("ships_1940-04-09", True):
        w = f"ships, {r['ship']}"
        sources_known(r, keys, w)
        if r["confidence"] not in CONFIDENCE:
            errors.append(f"{w}: confidence {r['confidence']!r}")
        if r["position"] not in ("target", "port", "sea"):
            errors.append(f"{w}: position {r['position']!r}")
        q = FWD.transform(number(r, "lon", w, -25, 60), number(r, "lat", w, 34, 72))
        if "sea" not in m.near(*q, reach=6):
            errors.append(f"{w}: no water within 6 km")


# In service or refitting on 1 September 1939: nation, kinds, lowest and highest accepted, where the number comes from.
NAVIES = [
    ("Germany", ("submarine",), 57, 57, "57 in all histories"), ("Germany", ("destroyer",), 21, 22, "21, with the last just ready"),
    ("United Kingdom", ("battleship", "battlecruiser"), 15, 15, "15"), ("United Kingdom", ("aircraft carrier",), 7, 7, "7"),
    ("United Kingdom", ("destroyer",), 175, 190, "about 184, dominions included"), ("United Kingdom", ("submarine",), 56, 60, "57 to 58"),
    ("France", ("battleship",), 7, 7, "7"), ("France", ("destroyer",), 58, 60, "58 without the torpedo boats"), ("France", ("submarine",), 75, 79, "77"),
    ("Italy", ("battleship",), 4, 4, "4, two of them rebuilding"), ("Italy", ("destroyer",), 57, 61, "59"), ("Italy", ("submarine",), 100, 110, "105"),
    ("Poland", ("destroyer",), 4, 4, "4"), ("Poland", ("submarine",), 5, 5, "5"),
]


def check_navy(m):
    keys = {r["key"] for r in table("sources")}
    flotillas = {r["id"]: r for r in table("submarine_flotillas", True)}
    ships, boats, seen, count = table("ships", True), table("submarines", True), set(), {}
    when = re.compile(r"(\d{4}(-\d\d(-\d\d)?)?)?$")
    for r in ships + boats + list(flotillas.values()):
        w = f"navy, {r['id']}"
        if r["id"] in seen:
            errors.append(f"{w}: twice")
        seen.add(r["id"])
        sources_known(r, keys, w)
        if r["nation"] not in m.name.values():
            errors.append(f"{w}: nation {r['nation']!r} is not on the map")
        if r["confidence"] not in CONFIDENCE:
            errors.append(f"{w}: confidence {r['confidence']!r}")
        if r.get("lat") and r["base"] not in ("Hamburg", "Bremen") and "sea" not in m.near(*FWD.transform(number(r, "lon", w, -25, 60), number(r, "lat", w, 34, 72)), reach=9):
            errors.append(f"{w}: no water within 9 km of {r['base']}")
    for r in ships + boats:
        w = f"navy, {r['id']}"
        for k in ("launched", "commissioned", "lost"):
            if not when.match(r[k]):
                errors.append(f"{w}: {k} is {r[k]!r}")
        if r["launched"] and r["commissioned"] and r["commissioned"] < r["launched"][:len(r["commissioned"])]:
            errors.append(f"{w}: in service before it was launched")
        if r["state"] not in ("ready", "refit", "reserve", "school", "building", "planned", "later", "foreign"):
            errors.append(f"{w}: state {r['state']!r}")
        if r["state"] in ("ready", "refit", "reserve") and r["commissioned"] > "1939-09-03":
            errors.append(f"{w}: {r['state']}, but in service only on {r['commissioned']}")
        if r.get("flotilla") and r["flotilla"] not in flotillas:
            errors.append(f"{w}: no flotilla {r['flotilla']}")
        if r["state"] in ("ready", "refit", "reserve"):
            k = r["nation"], r.get("kind", "submarine")
            count[k] = count.get(k, 0) + 1
    for nation, kinds, lo, hi, where in NAVIES if ships else ():
        n = sum(count.get((nation, k), 0) for k in kinds)
        print(f"{nation}: {n} {' and '.join(k + 's' for k in kinds)} (published: {where})")
        if not lo <= n <= hi:
            errors.append(f"{nation}: {n} {kinds[0]}s, expected {lo} to {hi}")
    print(f"{len(ships)} ships, {len(boats)} submarines in {len(flotillas)} flotillas")


CRAFT = ("torpedo boat|motor torpedo boat|submarine chaser|minesweeper|motor minesweeper|minesweeping trawler|anti-submarine trawler|escort ship|sloop|patrol vessel|minelayer|"
         "netlayer|gunboat|river gunboat|river monitor|armoured boat|tender|depot ship|training ship").split("|")
RIVER = {"Pińsk", "Toruń", "Kiev", "Shlisselburg", "Lahdenpohja", "Novi Sad", "Galați", "Ruse", "Budapest", "Dordrecht", "Mustvee"}      # no salt water


def check_sea(m):
    """Small craft, the ships of 1936, merchant fleets, routes and losses."""
    keys, seen = {r["key"] for r in table("sources")}, set()
    wet = lambda r, w, a, b: "sea" in m.near(*FWD.transform(number(r, b, w, -25, 60), number(r, a, w, 33, 72)), reach=12)
    when = re.compile(r"(\d{4}(-\d\d(-\d\d)?)?)?$")
    known = {r["id"] for n in ("ships", "submarines") for r in table(n, True)}
    for name in ("small_craft", "ships_1936-01-01"):
        rows, count = table(name, True), {}
        for r in rows:
            w = f"{name}, {r['id']}"
            if r["id"] in seen:
                errors.append(f"{w}: twice")
            seen.add(r["id"])
            sources_known(r, keys, w)
            if r["nation"] not in m.name.values() or r["confidence"] not in CONFIDENCE:
                errors.append(f"{w}: nation {r['nation']!r}, confidence {r['confidence']!r}")
            if name == "small_craft" and (r["kind"] not in CRAFT or not 1 <= number(r, "number", w, 1, 100)):
                errors.append(f"{w}: kind {r['kind']!r}")
            if name != "small_craft" and "_o_" not in r["id"] and r["id"] not in known:
                errors.append(f"{w}: neither in ships.tsv nor in submarines.tsv")
            if r["state"] not in ("ready", "refit", "reserve", "school", "building", "later"):
                errors.append(f"{w}: state {r['state']!r}")
            for k in ("launched", "commissioned", "lost"):
                if not when.match(r[k]):
                    errors.append(f"{w}: {k} is {r[k]!r}")
            day = "1939-09-03" if name == "small_craft" else "1936-01-01"
            if r["state"] in ("ready", "refit", "reserve", "school") and r["commissioned"] > day:
                errors.append(f"{w}: {r['state']}, but in service only on {r['commissioned']}")
            if r["lat"] and r["base"] not in RIVER | {"Hamburg", "Stettin"} and not wet(r, w, "lat", "lon"):
                errors.append(f"{w}: no water within 12 km of {r['base']}")
            count[r["nation"]] = count.get(r["nation"], 0) + int(r.get("number") or 1)
        print(f"{name}: {len(rows)} rows, " + ", ".join(f"{n} {k}" for n, k in count.items()))
    craft = {(r["nation"], r["class"]) for r in table("small_craft", True)}
    for r in table("small_craft_classes", True):
        w = f"class {r['class']} of {r['nation']}"
        if (r["nation"], r["class"]) not in craft:
            errors.append(f"{w}: no ship has it")
        for k, hi in (("tons", 7000), ("speed_kn", 55), ("men", 400), ("mines", 700), ("depth_charge_throwers", 8)):
            number(r, k, w, 0, hi)
        sources_known(r, keys, w)
    for r in table("merchant_fleets", True):
        w = f"merchant fleet of {r['nation']} on {r['day']}"
        date(r, "day", w)
        t = number(r, "tons", w, 1000, 2e7)
        if r["ships"] and not 200 < t / int(r["ships"]) < 5000:
            errors.append(f"{w}: {t / int(r['ships']):.0f} tons a ship")
        sources_known(r, keys, w)
    for r in table("sea_routes", True):
        w = f"route {r['id']}"
        if r["id"] in seen:
            errors.append(f"{w}: twice")
        seen.add(r["id"])
        for a, b in (("from_lat", "from_lon"), ("to_lat", "to_lon")):
            if r[a] and not m.near(*FWD.transform(number(r, b, w, -25, 60), number(r, a, w, 30, 72)), reach=20) & {"sea", "off the map"} and r["from"] not in ("Hamburg", "Stettin", "Rotterdam", "London", "Rouen") and r["to"] not in ("Hamburg", "Stettin", "Rotterdam", "London", "Rouen"):
                errors.append(f"{w}: no water within 20 km of {r[a]} {r[b]}")
        number(r, "ships_month", w, 1, 1000)
        words(r, w, kind="bulk trade ocean coast convoy supply ferry", confidence=" ".join(CONFIDENCE))
        sources_known(r, keys, w)
    parts = {}
    for r in table("sea_losses", True):
        w = f"losses at sea, {r['month']} {r['side']} {r['what']}"
        words(r, w, group="cause theatre total warships strength", confidence=" ".join(CONFIDENCE))
        sources_known(r, keys, w)
        if r["group"] in ("cause", "theatre", "total") and r["side"] != "German":
            p = parts.setdefault((r["month"], r["side"]), {}).setdefault(r["group"], [0, 0])
            p[0] += int(r["ships"])
            p[1] += int(r["tons"])
    for k, p in parts.items():
        if len({tuple(v) for v in p.values()}) > 1:
            errors.append(f"losses at sea, {' '.join(k)}: {p}")


def draw(m, units, path, at, nation, air=(), day="1939-09-01"):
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
                late = r["available"] > day
                d.rectangle((X - s, Y - s * 0.7, X + s, Y + s * 0.7), fill=None if late else c, outline=c, width=2)
            if px < 700 and (level != "corps" or px < 300):
                name = re.sub(r" (Infantry|Cavalry|Rifle)? ?(Division|Brigade).*", "", r["name"])
                d.text((X + s + 2, Y - 8), name, fill=c, font=f)
    for r in air:
        if r["level"] == "unit" and (not nation or r["nation"] == nation):
            X, Y = spot(*FWD.transform(float(r["lon"]), float(r["lat"])))
            c = COLOUR.get(r["nation"], (40, 40, 40))
            s = 5 if "bomber" in r["role"] else 4
            d.line((X - s, Y, X + s, Y), fill=c, width=2)
            d.line((X, Y - s, X, Y + s), fill=c, width=2)
            if px < 500:
                d.text((X + s + 2, Y - 7), r["name"][:28], fill=c, font=fs)
    im.save(path)


def check_battle(keys):
    """What the battle reads: weapons.tsv, vehicles.tsv and the battle's columns of company_types.tsv."""
    weapons, vehicles, companies = table("weapons"), table("vehicles"), table("company_types")
    names, cars = [r["name"] for r in weapons], [r["name"] for r in vehicles]
    for l, w in ((names, "weapons.tsv"), (cars, "vehicles.tsv")):
        for n in {n for n in l if l.count(n) > 1}:
            errors.append(f"{w}: {n} twice")
    for r in weapons:
        w = f"weapon {r['name']}"
        for k, a, b in (("range", 30, 40000), ("soft", 0, 10), ("noise", 0, 15), ("shots", 0, 30), ("hit500", 0, 0.5), ("p100", 0, 250), ("p500", 0, 250), ("p1000", 0, 250), ("indirect", 0, 1), ("minutes", 5, 400),
                        ("min_range", 0, 2000), ("smoke", 0, 1), ("air_range", 0, 12000), ("air", 0, 0.1)):
            number(r, k, w, a, b)
        if not float(r["p100"]) >= float(r["p500"]) >= float(r["p1000"]):
            errors.append(f"{w}: it pierces more from farther away")
        if float(r["min_range"]) >= float(r["range"]) or (float(r["hit500"]) > 0) != (float(r["shots"]) > 0) or not r["basis"]:
            errors.append(f"{w}: least range, shots without hits, or no basis")
        sources_known(r, keys, w)
    for r in vehicles:
        w = f"vehicle {r['name']}"
        for k, a, b in (("front", 3, 150), ("side", 3, 120), ("road", 5, 90), ("cross", 3, 50), ("crew", 1, 40)):
            number(r, k, w, a, b)
        if r["tonnes"]:
            number(r, "tonnes", w, 0.8, 75)
        if r["weapon"] not in names or r["gun"] and r["gun"] not in names or not r["basis"] or float(r["cross"]) > float(r["road"]):
            errors.append(f"{w}: weapon {r['weapon']!r} or gun {r['gun']!r} is not in weapons.tsv, or no basis, or faster off the road")
        sources_known(r, keys, w)
    lists = lambda t: [(x.rsplit(":", 1)[0], int(x.rsplit(":", 1)[1])) for x in t.split(",") if x]
    typical = {}
    for r in companies:
        w, own, wheels = f"company type {r['company_type']}", lists(r["weapons"]), lists(r["vehicles"])
        for n, c in own:
            if n not in names or not 0 < c <= 250:
                errors.append(f"{w}: weapon {n!r}, {c} of it")
        for n, c in wheels:
            if n not in cars or not 0 < c <= 60:
                errors.append(f"{w}: vehicle {n!r}, {c} of it")
        if len(own) > 4 or len(wheels) > 3 or bool(own) == bool(wheels):
            errors.append(f"{w}: at most four weapons or three vehicles, and one or the other")
        if (r["branch"] in ("Tank", "Tankette", "ArmouredCar", "Train")) != bool(wheels):
            errors.append(f"{w}: branch {r['branch']} and vehicles do not go together")
        piece = lambda i: len(own) > i and own[i][0] != "rifles" and "machine guns" not in own[i][0]
        if r["branch"] == "Artillery" and not piece(0) or r["branch"] in ("AntiTank", "AntiAir") and not (own[0][0] == "rifles" and piece(1)):
            errors.append(f"{w}: the guns are not where the battle looks for them")
        number(r, "march", w, 50, 600), number(r, "assault", w, 15, 400)
        if r["typical"]:
            if (r["nation"], r["typical"]) in typical or r["typical"] not in ("rifle", "gun", "tank"):
                errors.append(f"{w}: typical {r['typical']!r}")
            typical[r["nation"], r["typical"]] = 1
    # As long as the code has its own copy, the first rows must be the same.
    code = open(ROOT + "/src/sim/data.cpp", encoding="utf-8").read()
    if "const Weapon weapons[]" in code:
        body = lambda name: re.findall(r'\{"([^"]+)",\s*([^{}]*)\}', code[code.index(name):code.index("};", code.index(name))])
        for i, (n, v) in enumerate(body("const Weapon weapons[]")):
            v, r = [x.strip().rstrip("f") for x in v.split(",")], weapons[i]
            have = [r[k] for k in ("range", "soft", "noise", "shots", "hit500", "p100", "p500", "p1000", "indirect", "minutes")]
            if n != r["name"] or any(abs(float({"true": 1, "false": 0}.get(a, a)) - float(b)) > 1e-6 for a, b in zip(v, have)):
                errors.append(f"weapons.tsv: row {i + 1} is not {n} of src/sim/data.cpp")
        for i, (n, v) in enumerate(body("const Vehicle vehicles[]")):
            r = vehicles[i]
            if n != r["name"] or [float(x) for x in v.split(",")[:5]] != [float(r[k]) for k in ("front", "side", "road", "cross", "crew")]:
                errors.append(f"vehicles.tsv: row {i + 1} is not {n} of src/sim/data.cpp")
    print(f"{len(weapons)} weapons, {len(vehicles)} vehicles, {len(companies)} company types for the battle")


def check_structure(types, keys):
    """Divisions as they are built: every part exists and is used, and the tree comes to the layout and to the division's published totals."""
    import structure
    tables = {n: table(n) for n in ("equipment", "support_units", "formations", "structure")}
    if errors and not all(tables.values()):
        return
    kinds, designs = set(), set()
    for name, found, column in (("types", kinds, "equipment"), ("designs", designs, "id")):
        lines = [l.rstrip("\n").split("\t") for l in open(ROOT + f"/data/nation/{name}.tsv", encoding="utf-8") if l[0] != "#"]
        for c in lines[1:]:
            found.update(p.split("=")[0] for p in c[lines[0].index(column)].split())
    for r in tables["equipment"]:
        if r["kind"] not in kinds | {"heavy_tank", "medium_tank", "support_tank", "light_tank", "flak_heavy", "siege_gun"}:
            errors.append(f"equipment {r['id']}: the economy has no kind {r['kind']!r}")
        if r["design"] and r["design"] not in designs:
            errors.append(f"equipment {r['id']}: no design {r['design']!r} in data/nation/designs.tsv")
    for n in tables:
        for r in tables[n]:
            sources_known(r, keys, f"{n}: {r.get('id') or r['owner']}")
            if r.get("confidence", "low") not in CONFIDENCE:
                errors.append(f"{n}: {r.get('id') or r['owner']}: confidence {r['confidence']!r}")
    s = structure.Structure()
    used, owners = set(), set()
    for r in tables["structure"]:
        there = {"formation": s.formations, "company": s.companies, "support": s.support}.get(r["part_kind"], {})
        if r["part"] not in there:
            errors.append(f"structure of {r['owner']}: no {r['part_kind']} {r['part']!r}")
        if r["owner"] not in s.types and r["owner"] not in s.formations:
            errors.append(f"structure: {r['owner']!r} is neither a division type nor a formation")
        used.add(r["part"])
        owners.add(r["owner"])
    for i in sorted((set(s.formations) | set(s.support)) - used):
        errors.append(f"structure: nothing uses {i}")
    for i in sorted(set(s.formations) - owners):
        errors.append(f"structure: {i} has no parts")
    for n, r in list(s.companies.items()) + list(s.support.items()):
        for e in r["equipment"].split():
            if e.split(":")[0] not in s.equipment:
                errors.append(f"{n}: no equipment {e!r}")
    if errors:
        return
    layout = {}
    for r in table("company_layout"):
        k = (r["company_type"], r["role"])
        layout.setdefault(r["type"], {})[k] = layout.get(r["type"], {}).get(k, 0) + int(r["count"])
    for t in sorted(set(layout) ^ (owners & set(s.types))):
        errors.append(f"{t}: only one of company_layout.tsv and structure.tsv has it")
    worst = []
    for t in sorted(owners & set(layout)):
        have = {}
        for n, kind, part, role in s.leaves(t):
            if not role:
                errors.append(f"structure of {t}: {part} has no role")
            if kind == "company":
                have[part, role] = have.get((part, role), 0) + n
        for k in sorted(set(have) | set(layout[t])):
            if have.get(k, 0) != layout[t].get(k, 0):
                errors.append(f"{t}: {have.get(k, 0)} of {k[0]} ({k[1]}) in structure.tsv, {layout[t].get(k, 0)} in company_layout.tsv")
        got, y = s.totals(t), types[t]
        ours = "ours" in y["source"] or "memory" in y["source"]
        off = got["men"] / float(y["men"]) - 1
        worst.append((abs(off), t, off))
        if abs(off) > (0.26 if ours else 0.13):
            errors.append(f"structure of {t}: {got['men']} men, its type has {y['men']}")
        for k in ("guns", "at_guns", "tanks"):
            want = float(y[k])
            count = got[k]
            if k == "tanks":                                    # the types count armoured cars where there is little heavier
                count = min(count, count + got["cars"], key=lambda c: abs(c - want))
            if abs(count - want) > max(0 if k == "guns" else 8, 0.3 * want):
                errors.append(f"structure of {t}: {count} {k}, its type has {want:.0f}")
    worst.sort(reverse=True)
    print(f"structure: {len(worst)} division types out of {len(s.formations)} formations, {len(s.companies)} company types and {len(s.support)} support units; "
          f"men within {worst[len(worst) // 2][0]:.0%} of the published strength for half of them, furthest off: " + ", ".join(f"{t} {o:+.0%}" for _, t, o in worst[:4]))


# Ranks as each army called them (the Red Army's in Latin letters). A word that is not here is a mistake or a translation.
RANKS = {
    "Germany": "Oberst|Generalmajor|Generalleutnant|General der (Infanterie|Kavallerie|Artillerie|Panzertruppe|Pioniere|Gebirgstruppe|Flieger|Nachrichtentruppe|Fallschirmtruppe)|Generaloberst|Generalfeldmarschall|SS-Standartenführer|SS-Oberführer|SS-(Brigade|Gruppen|Obergruppen)führer",
    "Poland": "podpułkownik|pułkownik|generał brygady|generał dywizji|generał broni|marszałek Polski",
    "Soviet Union": "polkovnik|kombrig|komdiv|komkor|komandarm 2nd rank|komandarm 1st rank|general-maior( tankovykh voisk)?|general-leitenant( tankovykh voisk)?|general-polkovnik( tankovykh voisk)?|general armii|marshal Sovetskogo Soyuza",
    "France": "colonel|général de brigade|général de division|général de corps d'armée|général d'armée",
    "United Kingdom": "colonel|brigadier|major-general|lieutenant-general|general|field marshal",
    "Belgium": "colonel|général-major|lieutenant-général", "Slovakia": "generál|brigádny generál",
    "Italy": "generale di brigata|generale di divisione|generale di corpo d'armata|generale d'armata|maresciallo d'Italia", "Romania": "general( de brigadă| de divizie)?",
    "Hungary": "vezérőrnagy|altábornagy|vezérezredes", "Yugoslavia": "armijski đeneral", "Greece": "stratarchis", "Turkey": "orgeneral", "Finland": "eversti|kenraalimajuri|kenraaliluutnantti|sotamarsalkka",
    "Estonia": "kindralleitnant", "Latvia": "ģenerālis", "Lithuania": "brigados generolas|generolas( majoras)?", "Netherlands": "generaal(-majoor)?", "Norway": "general(major|løytnant)?", "Sweden": "generallöjtnant",
    "Switzerland": "General", "Spain": "general de brigada|general de división|teniente general", "Denmark": "generalmajor",
}
MONTHS = "January February March April May June July August September October November December".split()
# "Killed in May 1945", "hanged on 8 August 1944": a man's own death as his note tells it. Deaths of others have a plural or an object before the date.
DEATH = re.compile(r"\b(?:[Kk]illed(?: himself)?|[Dd]ied|[Hh]anged|[Ee]xecuted|[Ss]hot(?: himself| down)?|[Mm]urdered|[Pp]ut to death)\b((?:(?!\b(?:men|prisoners|hostages|civilians|people|Jews|Poles|when|for)\b)[^.;,:]){0,45}?)"
                   r"\b(?:on|in) (?:(\d{1,2}) )?(?:(" + "|".join(MONTHS) + r") )?(19\d\d)\b")
OTHERS = re.compile(r"\b(were|men|prisoners|hostages|civilians|people|Jews|Poles|troops|soldiers|division|corps|defenders|villagers)\b[^.;:]*$")


MARKS = ("convicted", "acquitted", "charged", "overturned")
# Who decided: a court, or a body that keeps an official list. Without one of these words in the note, and a year, there is no mark.
BODY = re.compile(r"\b([Cc]ourts?|[Tt]ribunal|Trial|[Cc]ommission|CROWCASS|British government)\b")
VERDICT = {"convicted": r"sentenced to|years|\blife\b|death", "acquitted": r"acquitted", "charged": r"[Cc]harged|[Ll]isted|\blist\b|named|Named|indictment|decided",
           "overturned": r"annulled|cleared|not confirm"}
CRIME = re.compile(r"murder|massacre|war crim|hostage|Jew|\b(?:had|have|be|ordered)\b[^.;]*\bshot\b|reprisal|to shoot|commissars|camps? at|into camps|gas used", re.I)
GUIDES = {"wikidata", "enwiki", "dewiki", "frwiki", "itwiki", "eswiki", "ruwiki", "plwiki", "fiwiki", "skwiki", "niehorster", "niehorster_org", "generalsdk"}      # dates and careers, or encyclopaedias


def mark_wrong(r):
    """What a row says of crimes: only a court's or an official body's word is a mark, and it is in the note with its date; nothing of it from memory."""
    out, mark, src = [], r["war_crimes"], [s.split(" ")[0] for s in r["source"].split(",")]
    if mark and mark not in MARKS:
        return [f"war_crimes {mark!r} is none of {', '.join(MARKS)}"]
    said = r["note"].split("War crimes: ", 1)[1] if "War crimes: " in r["note"] else ""
    if mark:
        if not said:
            out.append(f"{mark}, but the note has no 'War crimes: '")
        elif not (any(BODY.search(p) and re.search(r"\b(19|20)\d\d\b", p) for p in re.split(r"[.;] ", said)) and re.search(VERDICT[mark], said)):
            out.append(f"{mark}, but the note does not name the court or body with the year and what it decided")
    elif said:
        out.append("the note says 'War crimes: ', which is for what a court or an official body decided, and there is no mark")
    if mark and "memory" in src:
        out.append(f"{mark} with the source memory")
    if (mark or CRIME.search(r["note"])) and r["confidence"] == "high" and not set(src) - GUIDES - {"memory"}:
        out.append("a crime in the note, confidence high, and no source but encyclopaedias")
    return out


def disagreements(r):
    """What a commander's row says against itself."""
    out = []
    died = r["died"].split("-") if r["died"] else []
    for m in DEATH.finditer(r["note"]):
        if OTHERS.search(re.split(r"[.;:]", r["note"][:m.start()])[-1]):
            continue
        said = [m[4]] + ([f"{MONTHS.index(m[3]) + 1:02d}"] if m[3] else []) + ([f"{int(m[2]):02d}"] if m[2] and m[3] else [])
        n = min(len(said), len(died))
        if died and said[:n] != died[:n]:
            out.append(f"died {r['died']}, but the note has {m[0].strip()!r}")
    for p in r["posts_other"].split() + ["1939-09-01:" + u for u in r["posts_1939"].split()] + ["1940-05-10:" + u for u in r["posts_1940"].split()]:
        day = p.split(":")[0]
        if r["died"] and day[:len(r["died"])] > r["died"]:
            out.append(f"died {r['died']}, but holds {p}")
        if r["born"] and int(day[:4]) - int(r["born"][:4]) < 30:
            out.append(f"born {r['born']}, but holds {p}")
    grades = re.split(r"\|(?![^(]*\))", RANKS.get(r["nation"], ""))
    grade = {}
    for k in ("rank_1936", "rank_1939", "rank_1940", "rank_highest"):
        grade[k] = next((i for i, g in enumerate(grades) if r[k] and re.fullmatch(g, r[k])), None)
        if r[k] and grade[k] is None:
            out.append(f"{k} {r[k]!r} is not a rank of {r['nation']} in its own words")
    for a, b in (("rank_1936", "rank_1939"), ("rank_1936", "rank_highest"), ("rank_1939", "rank_1940"), ("rank_1939", "rank_highest"), ("rank_1940", "rank_highest")):
        # The Red Army changed its ranks in 1940: old and new ones are not to be compared.
        if grade[a] is not None and grade[b] is not None and grade[b] < grade[a] and r["nation"] != "Soviet Union":
            out.append(f"{a} {r[a]}, but {b} {r[b]}")
    return out


def check_commanders(keys):
    """Every commander named in the unit files has one row, with the posts the unit files give him and dates that can be true."""
    men, named = table("commanders"), set()
    if not men:
        return
    where = {}
    for name in ["units"] + ["units_" + d for d in DAYS] + ["units_later", "units_1936-01-01"]:
        for r in table(name):
            where.setdefault(r["id"], set()).add(r["commander"])
            if name != "units_1936-01-01" and r["commander"] and r["level"] in ("army_group", "front", "army", "corps", "division", "brigade"):
                named.add((r["nation"], r["commander"]))
    seen, ids = {}, set()
    came = {}                                       # unit -> the day on which the man its file names took it over, where his row says so
    for r in men:
        for day, u in (p.split(":") for p in r["posts_other"].split()):
            if where.get(u, set()) & {r["name"], *r["also"].split("; ")}:
                came[u] = min(day, came.get(u, day))
    for r in men:
        w = f"commander {r['id']}"
        if r["id"] in ids:
            errors.append(f"{w}: twice")
        ids.add(r["id"])
        names = [r["name"]] + [n for n in r["also"].split("; ") if n]
        for n in names:
            if (r["nation"], n) in seen:
                errors.append(f"{w}: {n} is also {seen[r['nation'], n]}")
            seen[r["nation"], n] = r["id"]
        units = r["posts_1939"].split() + r["posts_1940"].split() + [p.split(":")[1] for p in r["posts_other"].split()]
        after = {u for day, u in (p.split(":") for p in r["posts_other"].split()) if u in came and day > came[u]}       # a successor: the files have the first only
        for u in units:
            if u not in after and not where.get(u, set()) & set(names):
                errors.append(f"{w}: no file has him at {u}")
        if not units:
            errors.append(f"{w}: no post")
        for k in ("born", "died"):
            if r[k] and not re.fullmatch(r"1[89]\d\d(-\d\d(-\d\d)?)?", r[k]):
                errors.append(f"{w}: {k} {r[k]!r}")
        if r["born"] and not "1855" <= r["born"][:4] <= "1915" or r["died"] and r["died"] < "1939" and r["id"] not in {q["id"] for q in table("purged")}:
            errors.append(f"{w}: born {r['born']}, died {r['died']}")
        if r["confidence"] not in CONFIDENCE:
            errors.append(f"{w}: confidence {r['confidence']!r}")
        for d in disagreements(r) + mark_wrong(r):
            errors.append(f"{w}: {d}")
        sources_known(r, keys, w)
    for n in sorted(named - set(seen)):
        errors.append(f"commanders.tsv: nobody called {n[1]} ({n[0]})")
    kinds = {"risk": range(-2, 3), "pace": range(-2, 3), "obedience": range(-2, 3), "craft": ("armour", "plan", "defence", "mountains")}
    for r in table("characters"):                                  # each with a reason and a source, and nothing read out of a crime
        w = f"character {r['id']} {r['dial']}"
        if r["id"] not in ids:
            errors.append(f"{w}: no such commander")
        if r["dial"] not in kinds or r["value"] not in [str(v) for v in kinds[r["dial"]]]:
            errors.append(f"{w}: {r['value']!r}")
        if not r["why"] or not r["source"]:
            errors.append(f"{w}: no reason or no source")
        if CRIME.search(r["why"]):
            errors.append(f"{w}: a crime is no trait")
    print(f"{len(men)} commanders, {sum(bool(r['born']) for r in men)} with dates of life, {sum(bool(r['rank_1939'] or r['rank_1940']) for r in men)} with a rank, "
          f"{sum(bool(r['note']) for r in men)} with a note, "
          + ", ".join(f"{sum(r['war_crimes'] == m for r in men)} {m}" for m in MARKS))


def span(row, key, where, high=2e6):
    """A number, a range "a-b" or nothing; gives (low, high) or None."""
    if not row[key]:
        return None
    if not re.fullmatch(r"\d+(\.\d+)?(-\d+(\.\d+)?)?", row[key]):
        errors.append(f"{where}: {key} is {row[key]!r}, neither a number nor a range")
        return None
    v = [float(x) for x in row[key].split("-")]
    if v[0] > v[-1] or v[-1] > high:
        errors.append(f"{where}: {key} is {row[key]}")
    return v[0], v[-1]


def km(a, b, c, d):
    return math.hypot((a - c) * 111.2, (b - d) * 111.2 * math.cos(math.radians((a + c) / 2)))


def words(row, where, **allowed):
    for k, v in allowed.items():
        if row[k] not in v.split(" "):
            errors.append(f"{where}: {k} is {row[k]!r}")


BOX = {"west": (42, 59, -6, 9), "1936-01-01": (25, 72, -30, 60), "1938-10-01": (33, 56, -9, 25), "": (47.5, 56.5, 13, 30), "1939-11-30": (59.5, 70.5, 22, 36), "1940-04-09": (54, 72, 4, 32), "1940-05-10": (43, 57.5, -6, 14), "1940": (43, 72, -5, 32)}   # south, north, west, east


def inside(row, where, day="", lat="lat", lon="lon"):
    s, n, w, e = BOX[day]
    if row[lat] or row[lon]:
        number(row, lat, where, s, n), number(row, lon, where, w, e)


def check_battles(units, keys, name="battles", box="", first=datetime.date(1939, 9, 1), last=datetime.date(1939, 10, 6)):
    """The battles of September 1939, or of 1940: known units, days in order, numbers that can be true, and no claim called sure."""
    rows, seen = table(name, optional=bool(box)), set()
    nation = {u["id"]: u["nation"] for u in units}
    for r in rows:
        w = f"battle {r['id']}"
        if r["id"] in seen:
            errors.append(f"{w}: twice")
        seen.add(r["id"])
        a, b = date(r, "day", w), date(r, "until", w)
        if a and b and not first <= a <= b <= last:
            errors.append(f"{w}: {a} to {b}")
        inside(r, w, box)
        words(r, w, figures=" own count estimate mixed claim", confidence=" ".join(CONFIDENCE))
        if bool(r["figures"]) != any(r[k] for k in ("dead", "wounded", "missing", "prisoners", "total", "tanks_out", "tanks_lost", "guns")):
            errors.append(f"{w}: numbers without their kind, or a kind without numbers")
        if r["side"] not in {u["nation"] for u in units}:
            errors.append(f"{w}: side {r['side']!r}")
        for u in r["units"].split():
            if u not in nation:
                errors.append(f"{w}: no unit {u}")
            elif nation[u] != r["side"]:
                errors.append(f"{w}: {u} is not of {r['side']}")
        v = {k: span(r, k, w) for k in ("dead", "wounded", "missing", "prisoners", "total", "tanks_out", "tanks_lost", "guns")}
        if v["total"] and v["dead"] and v["dead"][0] > v["total"][1]:
            errors.append(f"{w}: more dead than losses in all")
        if v["tanks_out"] and v["tanks_lost"] and v["tanks_lost"][0] > v["tanks_out"][1]:
            errors.append(f"{w}: more tanks lost than out")
        if r["figures"] == "claim" and r["confidence"] == "high":
            errors.append(f"{w}: a claim with confidence high")
        sources_known(r, keys, w)
    if rows:
        kind = {f: sum(r["figures"] == f for r in rows) for f in "own count estimate mixed claim".split()}
        print(f"{name}: {len(rows)} rows on {len({r['battle'] for r in rows})} battles, figures " + ", ".join(f"{n} {f}" for f, n in kind.items()) + f", {sum(not r['figures'] for r in rows)} rows without numbers")


def check_sectors(units, keys):
    """The west in September 1939: who held the line from where to where."""
    where, rows, total = {u["id"] for u in units}, table("sectors_1939-09"), {}
    for r in rows:
        w = f"sector {r['sector']} ({r['holder']})"
        if r["unit"] not in where:
            errors.append(f"{w}: no such unit")
        d = km(*(float(r[k]) for k in ("from_lat", "from_lon", "to_lat", "to_lon")))
        if abs(d - number(r, "km", w, 1, 90)) > 1:
            errors.append(f"{w}: {d:.0f} km from end to end, the file says {r['km']}")
        inside(r, w, "1940-05-10", "from_lat", "from_lon"), inside(r, w, "1940-05-10", "to_lat", "to_lon")
        words(r, w, level="division group regiment garrison", confidence=" ".join(CONFIDENCE))
        if not re.fullmatch(r"1939-0[89](-\d\d)?", r["since"]) or (r["until"] and r["until"] <= r["since"]):
            errors.append(f"{w}: since {r['since']!r}, until {r['until']!r}")
        sources_known(r, keys, w)
        total[r["unit"][:3]] = total.get(r["unit"][:3], 0) + 1
    print("sectors_1939-09: " + ", ".join(f"{n} of {k}" for k, n in total.items()))


def check_positions(units, keys, day=""):
    """Where the parts stood on the first morning, and the works of concrete."""
    tail = "_" + day if day else ""
    where, far, rows = {u["id"]: u for u in units}, {}, table("positions" + tail, optional=bool(day))
    for r in rows:
        w = f"position {r['unit']} {r['part']}"
        if r["unit"] not in where:
            errors.append(f"{w}: no such unit")
            continue
        box = day or ("west" if where[r["unit"]]["nation"] in ("France", "United Kingdom") else "")
        inside(r, w, box), inside(r, w, box, "target_lat", "target_lon")
        number(r, "facing", w, 0, 359) if r["facing"] else None
        number(r, "width_km", w, 0, 170) if r["width_km"] else None
        for k in ("regiment", "battalion"):
            if r[k] and not re.fullmatch("[1-6]", r[k]):
                errors.append(f"{w}: {k} is {r[k]!r}")
        words(r, w, level="division group regiment battalion garrison", mission="attack hold screen reserve march assembling garrison landing airborne works", prepared="none field obstacles bunkers",
              job=" line tanks guns scouts anti_tank engineers services", confidence=" ".join(CONFIDENCE))
        u = where[r["unit"]]
        d = km(float(r["lat"]), float(r["lon"]), float(u["lat"]), float(u["lon"]))
        if abs(d - number(r, "km_from_unit", w)) > 1.5:
            errors.append(f"{w}: {d:.0f} km from its unit, the file says {r['km_from_unit']}")
        if d > 12:
            far[r["unit"]] = far.get(r["unit"], 0) + 1
        sources_known(r, keys, w)
    if rows:
        print(f"positions{tail}: {len(rows)} rows of {len({r['unit'] for r in rows})} units; {sum(far.values())} parts of {len(far)} units more than 12 km from their unit")
    forts, count = table("positions_forts" + tail, optional=bool(day)), {}
    for r in forts:
        w = f"works {r['name']}"
        inside(r, w, day)
        words(r, w, **{"class": "field heavy coast guardhouse command oldfort great small light"}, state="ready manned armed unfitted partly raw begun trenches stripped empty", confidence=" ".join(CONFIDENCE))
        if r.get("facing"):
            number(r, "facing", w, 0, 359)
        for u in filter(None, r["units"].split(",")):
            if u not in where:
                errors.append(f"{w}: no unit {u}")
        v = {k: span(r, k, w, 1000) for k in ("planned", "finished", "begun", "dummies")}
        if v["planned"] and v["finished"] and v["finished"][0] > v["planned"][1]:
            errors.append(f"{w}: more finished than planned")
        if v["finished"]:
            n = count.setdefault(r["class"], [0, 0])
            n[0] += v["finished"][0]
            n[1] += v["finished"][1]
        for p in filter(None, r["points"].split(";")):
            if not re.fullmatch(r"\d+\.\d+ \d+\.\d+", p) or km(float(p.split()[1]), float(p.split()[0]), float(r["lat"]), float(r["lon"])) > (130 if r["class"] == "field" and "ine" in r["name"] else 25):
                errors.append(f"{w}: point {p}")
        sources_known(r, keys, w)
    if forts:
        print(f"{len(forts)} rows of works: " + ", ".join(f"{a:.0f}" + (f"-{b:.0f}" if b > a else "") + f" {c}" for c, (a, b) in sorted(count.items())))


def main():
    a = argparse.ArgumentParser()
    a.add_argument("--vec", default=os.path.join(os.environ.get("WW2_DATA", os.path.expanduser("~/ww2-data/out")), "europe.vec"))
    a.add_argument("--png")
    a.add_argument("--at", type=float, nargs=3)
    a.add_argument("--nation")
    a.add_argument("--day", choices=sorted(DAYS), help="draw the map of that day")
    a.add_argument("--air", action="store_true", help="draw the air units and not the divisions")
    a = a.parse_args()
    m = Map(a.vec)
    units = check(m)
    air = check_attached(m, units)
    over = check_changes(units)
    check_rebuilt(units)
    days = {d: check_day(m, d, units, over) for d in DAYS if os.path.exists(DATA + "units_" + d + ".tsv")}
    before = check_peace(m)
    check_growth(units, before)
    check_spain({r["key"] for r in table("sources")})
    check_reserves(before)
    check_air_raising(m)
    check_attached(m, before, "1936-01-01")
    check_attached(m, check_peace(m, "1938-10-01"), "1938-10-01")
    check_companies_1938()
    check_ships(m)
    check_navy(m)
    check_sea(m)
    keys = {r["key"] for r in table("sources")}
    check_battles(units, keys)
    check_positions(units, keys)
    check_sectors(units, keys)
    north, west = (days.get(d, []) for d in ("1940-04-09", "1940-05-10"))
    check_battles(list({u["id"]: u for u in units + north + west}.values()), keys, "battles_1940", "1940", datetime.date(1940, 4, 9), datetime.date(1940, 6, 25))
    check_attached(m, north, "1940-04-09")
    check_attached(m, west, "1940-05-10")
    check_tanks(west)
    winter = days.get("1939-11-30", [])
    check_battles(list({u["id"]: u for u in units + winter}.values()), keys, "battles_1939-11-30", "1939-11-30", datetime.date(1939, 11, 30), datetime.date(1940, 3, 13))
    check_positions(winter, keys, "1939-11-30")
    check_positions(north, keys, "1940-04-09")
    check_positions(west, keys, "1940-05-10")
    for n in notes:
        print("note:", n)
    for e in errors:
        print("WRONG:", e)
    if a.png:
        shown = days.get(a.day, []) if a.day else units
        draw(m, [] if a.air else [u for u in shown if u.get("x") is not None and "later" not in u], a.png, a.at, a.nation, air if a.air else (), a.day or "1939-09-01")
    print("%d units, %d air units, %d wrong" % (len(units), len(air), len(errors)))
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
