#!/usr/bin/env python3
"""Check data/world: ids, days, coordinates, sums. Returns 0 when all is well. A second or two.

    world_check.py [--ne NE_DIR [--png FILE [--year 1939] [--box W S E N] [--wide 1600]]]

--ne: the folder of ne_10m_admin_1_states_provinces; then it is also looked up on whose land every formation stands (some seconds; needs
pyshp, shapely). --png draws the owners with the cuts over them (hatched: another's army) and the formations; needs pillow too. The
check itself needs only Python.
"""
import argparse, math, os, re, sys

HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../data/world/")
OOB = "../oob/"
DAYS = {"1936": "1936-01-01", "1939": "1939-09-01"}
ARMIES = {"1936": "1936-01-01", "1937": "1937-07-07", "1939": "1939-09-01", "1941": "1941-12-07"}          # days of units_*; 1937 and 1941 have Asia only
ERA = {"1936": "1936", "1937": "1936", "1939": "1939", "1941": "1939"}                                     # whose columns in countries.tsv and cuts.tsv serve that day
LEVELS = "army_group front army corps division brigade battalion".split()
KINDS = "state dominion colony protectorate mandate condominium territory department puppet occupied warlord rebel leased city company province none".split()
WORLD = {"1936": 2180e6, "1939": 2250e6}          # people on earth: worldpop in sources.tsv
bad = 0


def wrong(*what):
    global bad
    bad += 1
    print("wrong:", *what)


def table(name):
    if not os.path.exists(HERE + name):
        return []
    head, out = None, []
    for n, line in enumerate(open(HERE + name, encoding="utf-8"), 1):
        line = line.rstrip("\n")
        if not line or line.startswith("#"):
            continue
        cells = line.split("\t")
        if head is None:
            head = cells
            continue
        if len(cells) != len(head):
            wrong(f"{name}:{n}: {len(cells)} columns, not {len(head)}: {line[:60]}")
        out.append(dict(zip(head, cells + [""] * len(head)), line=n))
    return out


def ring(text):
    return [tuple(float(v) for v in p.split()) for p in text.split(";")]


def place(name, row, lon="lon", lat="lat"):
    try:
        x, y = float(row[lon]), float(row[lat])
        if not (-180 <= x <= 180 and -90 <= y <= 90):
            raise ValueError
    except ValueError:
        wrong(name, row["line"], "no such place:", row[lon], row[lat])


def check():
    lands = {r["id"]: r for r in table("countries.tsv")}
    groups = {r["id"] for r in table("groups.tsv")}
    people = {"1936": {}, "1939": {}}
    for i, r in lands.items():
        place("countries", r)
        if not re.fullmatch("[A-Z]{2,3}", i):
            wrong("countries: id", i)
        for y in ("1936", "1939"):
            if r["kind_" + y] not in KINDS:
                wrong("countries:", i, "kind", r["kind_" + y])
            for f in ("under_" + y, "group")[:1 + (y == "1936")]:
                if r[f] and r[f] not in lands and not (f == "group" and r[f] in groups):
                    wrong("countries:", i, f, r[f])
            if (r["kind_" + y] == "none") != (not r["people_" + y]):
                wrong("countries:", i, "people without the land, or the other way round, in", y)
            if r["people_" + y]:
                top = i
                while lands[top]["under_" + y]:
                    top = lands[top]["under_" + y]
                people[y][top] = people[y].get(top, 0) + int(r["people_" + y])
        if not re.fullmatch("[0-9a-f]{6}", r["colour"]):
            wrong("countries:", i, "colour", r["colour"])
    if len(lands) != len(table("countries.tsv")):
        wrong("countries: an id twice")
    cut = {r["id"]: r for r in table("cuts.tsv")}
    units = table("owners.tsv")
    codes = {r["adm1"] for r in units}
    used = set()
    for r in units + list(cut.values()):
        for y in ("1936", "1939"):
            for f in ("owner_", "holder_"):
                v = r[f + y]
                if not v:
                    continue
                used.add(v)
                if v not in lands:
                    wrong("no such country:", v, "in", r.get("adm1"), r.get("id", ""))
                elif lands[v]["kind_" + y] == "none":
                    wrong(v, "owns land in", y, "and did not exist:", r.get("id") or r["adm1"])
    for r in cut.values():
        for p in ring(r["points"]):
            place("cuts", dict(lon=p[0], lat=p[1], line=r["line"]))
        for u in r["adm1"].split(";"):
            if not any(c == u or u[-1] == "*" and c.startswith(u[:-1]) for c in codes):
                wrong("cuts:", r["id"], "no such unit", u)
        if (r["form"] == "line") != bool(r["width_km"]):
            wrong("cuts:", r["id"], "width")
    for r in table("places.tsv"):
        place("places", r)
        for f in ("owner_1936", "holder_1936", "owner_1939", "holder_1939"):
            for v in filter(None, r[f].split(";")):
                used.add(v)
                if v not in lands or lands[v]["kind_" + f[-4:]] == "none":
                    wrong("places:", r["id"], f, v)
    towns = table("names.tsv")
    for r in towns:
        place("names", r)
    held = {c["id"] for c in cut.values()} | codes | set(lands)
    for r in table("occupied.tsv"):
        for f in ("owner", "occupier", "government"):
            if r[f] and (r[f] not in lands or lands[r[f]]["kind_" + r["year"]] == "none"):
                wrong("occupied:", r["where"], f, r[f])
            used.add(r[f])
        if r["where"] not in held:
            wrong("occupied: no such cut, unit or land:", r["where"])
    told = {(r["where"], r["year"]) for r in table("occupied.tsv")}
    for r in units + list(cut.values()):
        for y in ("1936", "1939"):
            if r["holder_" + y] and not {(r.get("id"), y), (r.get("adm1"), y), (r["owner_" + y], y)} & told:
                wrong("held by another, and occupied.tsv says nothing:", r.get("id") or r["adm1"], y)
    if lands:
        print("no land in any table:", *sorted(set(lands) - used))
    for y in people:
        total = sum(people[y].values())
        if abs(total / WORLD[y] - 1) > 0.03:
            wrong(f"people of {y}: {total / 1e6:.0f} million, not about {WORLD[y] / 1e6:.0f}")
        print(y, f"{len([1 for r in lands.values() if r['kind_' + y] != 'none'])} lands, {total / 1e6:.0f} million people:",
              ", ".join(f"{i} {n / 1e6:.0f}" for i, n in sorted(people[y].items(), key=lambda v: -v[1])[:12]))
    print(len(units), "units,", len(cut), "cuts,", len(table("places.tsv")), "places,", len(towns), "towns' names")
    for name in sorted(os.listdir(HERE)) + ["states/" + f for f in sorted(os.listdir(HERE + "states"))]:
        if not name.endswith(".tsv"):
            continue
        for r in table(name):
            if r.get("confidence") not in (None, "high", "medium", "low"):
                wrong(name, r["line"], "confidence", r["confidence"])
            if r.get("confidence") == "high" and re.fullmatch("(memory|ours|,|;| )*", r["source"]):
                wrong(name, r["line"], "from memory alone, and high")


def forces(year):
    return table(f"units_{ARMIES[year]}.tsv")


def check_forces():
    """The armies: ids, parents, types, places in the words of data/oob; the men of each nation, to be looked at."""
    names = {}
    for r in table("countries.tsv"):
        names[r["name"]] = r
        names[r["name_1939"] or r["name"]] = r
    types = {r["type"]: r for f in ("division_types_1936.tsv", "division_types.tsv") for r in table(OOB + f)}
    ours = {r["type"]: r for r in table("division_types.tsv")}
    for t, r in ours.items():
        if t in types:
            wrong("division_types: data/oob has it already:", t)
        for f in "men horses trucks tanks guns at_guns battalions speed_km_day motorised armoured".split():
            if not r[f].isdigit():
                wrong("division_types:", t, f, r[f])
    types.update(ours)
    used = set()
    kept = {}                                            # sums of each day, for check_books
    for y in ARMIES:
        rows, men = forces(y), {}
        if not rows:
            continue
        old = {r["id"] for r in table(OOB + ("units_1936-01-01.tsv" if ERA[y] == "1936" else "units.tsv"))}
        ids = {r["id"] for r in rows}
        if len(ids) != len(rows):
            wrong(y, "an id twice:", *[i for i in ids if sum(r["id"] == i for r in rows) > 1])
        for r in rows:
            place(f"units {y}", r)
            w = f"units {y}: {r['id']}"
            if r["nation"] not in names or names[r["nation"]]["kind_" + ERA[y]] == "none":
                wrong(w, "nation", r["nation"])
            if not r["source"].strip(" ;,"):
                wrong(w, "without a source")
            if r["level"] not in LEVELS:
                wrong(w, "level", r["level"])
            if r["parent"] and r["parent"] not in ids | old or r["parent"] == r["id"]:
                wrong(w, "parent", r["parent"])
            field = r["level"] in ("division", "brigade", "battalion")
            if field != bool(r["type"]) or field != bool(r["strength_pct"]) or field != bool(r["available"]):
                wrong(w, "type, strength and day belong to divisions, brigades and battalions, to all of them and to them only")
            if r["type"]:
                used.add(r["type"])
                if r["type"] not in types:
                    wrong(w, "no such type:", r["type"])
                else:
                    men[r["nation"]] = men.get(r["nation"], 0) + int(types[r["type"]]["men"]) * int(r["strength_pct"]) // 100
            if r["available"] and not re.fullmatch(r"\d{4}-\d\d-\d\d", r["available"]):
                wrong(w, "day", r["available"])
            if r["id"] in old and r["id"] not in ("fra_lev",):
                wrong(w, "stands in data/oob too")
        kept[y] = (rows, men, types)
        nobody_twice(y, rows)
        print(y, len(rows), "formations,", sum(re.search(r"\bmemory\b", r["source"]) is not None for r in rows), "with something from memory; thousand men:", ", ".join(f"{n} {m / 1e3:.0f}" for n, m in sorted(men.items(), key=lambda v: -v[1])))
        air = table(f"air_units_{ARMIES[y]}.tsv")
        flying = {r["id"] for r in air}
        old = {r["id"] for r in table(OOB + ("air_units_1936-01-01.tsv" if ERA[y] == "1936" else "air_units.tsv"))}
        for r in air:
            place(f"air {y}", r)
            if r["nation"] not in names or r["parent"] and r["parent"] not in flying | old | ids or r["supports"] and r["supports"] not in ids or r["id"] in old:
                wrong(f"air {y}: {r['id']}", "nation, parent, supports, or the id stands in data/oob too:", r["nation"], r["parent"], r["supports"])
            if r["level"] == "unit" and not r["strength"].isdigit():
                wrong(f"air {y}: {r['id']}", "strength", r["strength"])
        print(y, len(air), "rows of the air,", sum(int(r["strength"] or 0) for r in air), "aircraft")
        if y not in DAYS:
            continue
        afloat = table(f"ships_{DAYS[y]}.tsv")
        if len({r["id"] for r in afloat}) != len(afloat):
            wrong(f"ships {y}: an id twice")
        for r in afloat:
            if r["base"]:
                place(f"ships {y}", r)
            if r["nation"] not in names or r["state"] not in "ready refit reserve school building planned".split() or not r["tons"].isdigit() or not re.fullmatch(r"(19|18)\d\d(-\d\d(-\d\d)?)?", r["commissioned"]):
                wrong(f"ships {y}: {r['id']}", r["nation"], r["state"], r["tons"], r["commissioned"])
            if r["state"] in ("ready", "reserve", "refit", "school") and r["commissioned"] > DAYS[y] and r["id"] != "chn_s_pinghai":
                wrong(f"ships {y}: {r['id']} is in service before it was commissioned:", r["commissioned"])
        sisters = {}
        for r in afloat:
            sisters.setdefault((r["nation"], r["kind"], r["class"]), []).append((int(r["tons"]), r["name"]))
        for c, s in sisters.items():
            if max(s)[0] > 1.1 * min(s)[0]:
                wrong(f"ships {y}: sisters of {c[2]} ({c[0]}) more than a tenth apart:", *min(s), *max(s))
        print(y, len(afloat), "ships of", len(sisters), "classes")
    ports = {r["base"] for r in table("bases.tsv")}
    for r in table("bases.tsv"):
        place("bases", r)
    for f in ("ships.tsv", "ships_1936-01-01.tsv", "small_craft.tsv"):
        for r in table(OOB + f):
            if r["base"] and not r["lat"] and r["base"] not in ports:
                wrong(f, r["id"], "a harbour without a place:", r["base"])
    if set(ours) - used:
        print("types nobody has:", *sorted(set(ours) - used), sep="\n  ")
    check_books(kept)
    check_companies(types)
    check_commanders()
    check_journeys()
    check_made()
    check_ways()
    check_rivers()
    check_motor_roads()
    check_harvests()
    for y in ("1939", "1941"):
        sides(y)


# Rank by rank as commanders.tsv has them; other nations of Asia's table have none yet.
RANKS = {"China": ["", "Zhongxiao", "Shangxiao", "Shaojiang", "Zhongjiang", "Zhongjiang (brevet Shangjiang)", "Erji Shangjiang", "Yiji Shangjiang", "Teji Shangjiang"],
         "Japan": ["", "Taisa", "Shosho", "Chujo", "Taisho", "Gensui"]}


def check_commanders():
    """Asia's commanders: everybody the units name has a row, with the posts they give him; and the rules of tools/oob/wip/README.md for what is told of men."""
    men = table("commanders.tsv")
    if not men:
        return
    where, named = {}, {}
    for y in ("1937", "1939", "1941"):
        for r in forces(y):
            if 60 < float(r["lon"]) < 180 and -13 < float(r["lat"]) < 62 and r["commander"]:
                where[y, r["id"]] = r["commander"].replace(", adviser", "")
                named.setdefault((y, r["id"]), r)
    done = set()
    if len({r["id"] for r in men}) != len(men):
        wrong("commanders: an id twice")
    for r in men:
        w, posts = "commanders: " + r["id"], [(y, u) for y in ("1937", "1939", "1941") for u in r["posts_" + y].split()]
        for p in posts:
            if where.get(p) != r["name"]:
                wrong(w, "is not at", *p)
            if p in done:
                wrong(w, "somebody else has it too:", *p)
            done.add(p)
        if not posts or not r["source"]:
            wrong(w, "no post or no source")
        for k in ("born", "died"):
            if r[k] and not re.fullmatch(r"(1[89]|20)\d\d(-\d\d(-\d\d)?)?", r[k]):
                wrong(w, k, r[k])
        if r["born"] and not "1855" <= r["born"][:4] <= "1915" or r["died"] and r["died"][:4] < max(posts)[0]:
            wrong(w, "born", r["born"], "died", r["died"], "with a post in", max(posts)[0])
        ranks = [r[k] for k in ("rank_1937", "rank_1939", "rank_1941", "rank_highest")]
        ladder = RANKS.get(r["nation"], [""])
        if any(q not in ladder for q in ranks) or [ladder.index(q) for q in ranks if q] != sorted(ladder.index(q) for q in ranks if q):
            wrong(w, "ranks", *ranks)
        if r["war_crimes"] not in ("", "convicted", "acquitted", "charged") or bool(r["war_crimes"]) != ("War crimes: " in r["note"]):
            wrong(w, "mark and note do not agree:", r["war_crimes"])
        if r["war_crimes"] and re.search(r"\bmemory\b", r["source"]):
            wrong(w, "a mark on memory")
        if r["war_crimes"] and r["confidence"] == "high" and not re.search("generalsdk|lawreports|imtfe", r["source"]):
            wrong(w, "high on an encyclopaedia alone")
    for p in sorted(set(where) - done):
        if where[p] != "Xiang Ying, Chen Yi":
            wrong("commanders: nobody called", where[p], *p)
    print(len(men), "commanders of Asia,", sum(bool(r["born"]) for r in men), "with a year of birth,", sum(any(r["rank_" + y] for y in ("1937", "1939", "1941")) for r in men), "with a rank,",
          sum(bool(r["note"]) for r in men), "with a note;", ", ".join(f"{sum(r['war_crimes'] == m for r in men)} {m}" for m in ("convicted", "acquitted", "charged")))


def check_journeys():
    """No division stands in Asia and arrives in Europe without a row that says how: journeys_1939-09-01.tsv."""
    here = {r["id"]: r for r in forces("1939")}
    later = {r["id"]: r for r in table(OOB + "units_later.tsv")}
    told = table("journeys_1939-09-01.tsv")
    for r in told:
        w, a, b = "journeys: " + r["id"], here.get(r["id"]), later.get(r["as"])
        if not a or not b:
            wrong(w, "no such row in units_1939-09-01.tsv or in units_later.tsv:", r["id"], r["as"])
            continue
        if (r["from_lat"], r["from_lon"]) != (a["lat"], a["lon"]) or (r["to_lat"], r["to_lon"], r["arrives"]) != (b["lat"], b["lon"], b["available"]):
            wrong(w, "does not go from where the one stands to where and when the other comes")
        if r["what"] not in ("travels", "two") or not r["source"] or not "1939-09-01" <= r["leaves"] <= r["arrives"]:
            wrong(w, r["what"], r["leaves"], r["arrives"])
    for i in sorted(set(here) & set(later) - {r["id"] for r in told}):
        wrong("units 1939:", i, "comes in units_later.tsv too, and journeys_1939-09-01.tsv says nothing")
    print(len(told), "divisions of Asia that Europe's tables have later")


def check_made():
    """What Japan and China made in arms: months in order, no period of a series twice, numbers, sources that exist."""
    rows, keys, last = table("arms_made.tsv"), {r["key"] for r in table("sources.tsv")} | {r["key"] for r in table(OOB + "sources.tsv")}, {}
    for r in rows:
        w, k = f"arms_made {r['line']}: {r['series']}", (r["nation"], r["series"])
        if not all(re.fullmatch(r"19\d\d-(0[1-9]|1[0-2])", r[c]) for c in ("from", "to")) or r["from"] > r["to"] or not re.fullmatch(r"\d+(\.\d+)?", r["per_month"]):
            wrong(w, r["from"], r["to"], r["per_month"])
        if any(a <= r["to"] and r["from"] <= b for a, b in last.get(k, [])):
            wrong(w, "two rows for one time")
        last.setdefault(k, []).append((r["from"], r["to"]))
        said(w, r, keys)
    for r in table("china_arsenals.tsv"):
        w = "china_arsenals: " + r["id"]
        if not (60 < float(r["lon"]) < 180 and -13 < float(r["lat"]) < 62) or not all(r[c].isdigit() for c in ("men", "cartridges", "rifles", "machine_guns", "mortars", "guns")):
            wrong(w, "place or numbers")
        said(w, r, keys)
    if rows:
        print(len(rows), "rows of arms made,", len(last), "series,", sum(r["confidence"] == "low" for r in rows), "of them low")


def check_ways():
    """The ways into China and what came over them: places on the way, months, nothing arriving over a way that is shut, no month counted twice."""
    ways, keys, last = {r["id"]: r for r in table("china_ways.tsv")}, {r["key"] for r in table("sources.tsv")} | {r["key"] for r in table(OOB + "sources.tsv")}, {}
    for r in ways.values():
        w = "china_ways: " + r["id"]
        spots = [tuple(map(float, p.split())) for p in r["points"].split(";")]
        if len(spots) < 2 or any(not (60 < x < 180 and -13 < y < 62) for x, y in spots) or r["shut"] and r["shut"] < r["opened"]:
            wrong(w, "places or days")
        said(w, r, keys)
    for r in table("china_in.tsv"):
        w, k = f"china_in {r['line']}: {r['way']}", (r["way"], r["measure"])
        if r["way"] not in ways or r["measure"] not in ("arrived", "carried", "could", "lies") or not r["tons_month"].isdigit() or r["from"] > r["to"]:
            wrong(w, "no such way, measure, number or months")
            continue
        if r["measure"] == "arrived" and (r["from"] < ways[r["way"]]["opened"][:7] or ways[r["way"]]["shut"] and r["to"] > ways[r["way"]]["shut"][:7]):
            wrong(w, "arrives over a way that is shut")
        if any(a <= r["to"] and r["from"] <= b for a, b in last.get(k, [])):
            wrong(w, "a month twice")
        last.setdefault(k, []).append((r["from"], r["to"]))
        said(w, r, keys)
    for r in table("china_arms_in.tsv"):
        said(f"china_arms_in {r['line']}", r, keys)


def check_rivers():
    """China's rivers for ships and its dykes: places in Asia, twelve depths, a flood that is not lower than the dry months, days, and that a shut river and a broken dyke are ones the tables know."""
    keys = {r["key"] for r in table("sources.tsv")} | {r["key"] for r in table(OOB + "sources.tsv")}
    here = lambda t: all(60 < float(p.split()[0]) < 180 and -13 < float(p.split()[1]) < 62 for p in t.split(";"))
    rivers, dykes = {r["id"]: r for r in table("china_rivers.tsv")}, {r["id"]: r for r in table("china_dykes.tsv")}
    for r in rivers.values():
        w, deep = "china_rivers: " + r["id"], [int(x) for x in r["draught_dm"].split()]
        if len(deep) != 12 or not here(r["points"]) or max(deep[4:9]) < max(deep) or bool(max(deep)) != bool(int(r["ship_t"])):
            wrong(w, "places, depths or ships")
        said(w, r, keys)
    for r in table("china_rivers_shut.tsv"):
        w = f"china_rivers_shut {r['line']}: {r['river']}"
        if r["river"] not in rivers or r["to"] and r["to"] < r["from"] or not here(r["lon"] + " " + r["lat"]):
            wrong(w, "no such river, days or place")
        said(w, r, keys)
    for r in dykes.values():
        if not here(r["points"]):
            wrong("china_dykes: " + r["id"], "places")
        said("china_dykes: " + r["id"], r, keys)
    for r in table("china_breaches.tsv"):
        w = f"china_breaches {r['line']}: {r['dyke']}"
        if r["dyke"] not in dykes and r["dyke"] != "hai" or not here(r["lon"] + " " + r["lat"]) or not re.fullmatch(r"19\d\d-\d\d-\d\d", r["day"]):
            wrong(w, "no such dyke, place or day")
        said(w, r, keys)


def check_motor_roads():
    """China's motor roads: ids that roads.tsv does not have, places in Asia, words, and the sums by province as the Bureau of Roads printed them."""
    keys = {r["key"] for r in table("sources.tsv")} | {r["key"] for r in table(OOB + "sources.tsv")}
    rows, known = table("china_roads.tsv"), {r["id"] for r in table("roads.tsv")}
    for r in rows:
        w = "china_roads: " + r["id"]
        spots = [tuple(map(float, p.split())) for p in r["points"].split(";")]
        if r["id"] in known or len(spots) < 2 or any(not (60 < x < 180 and -13 < y < 62) for x, y in spots) or r["surface"] not in ("metalled", "gravel", "earth", "track", "sand") \
                or not r["tons_day"].isdigit() or r["opened"] and not re.fullmatch(r"19\d\d(-\d\d)?", r["opened"]):
            wrong(w, "id, places or words")
        known.add(r["id"])
        said(w, r, keys)
    sums = table("china_road_sums.tsv")
    if sums and [sum(int(r[c]) for r in sums) for c in ("surfaced_km", "earth_km", "cars", "buses", "lorries", "others")] != [24259, 85490, 25549, 7904, 9147, 2445]:
        wrong("china_road_sums: not the sums of the book")
    for r in sums:
        said("china_road_sums: " + r["province"], r, keys)


def check_harvests():
    """China's rice and wheat: the provinces add up to the sums the books give, the seasons of a crop to the whole, and nothing is cut before it is sown."""
    keys = {r["key"] for r in table("sources.tsv")} | {r["key"] for r in table(OOB + "sources.tsv")}
    rows, years, seasons = table("china_harvests.tsv"), table("china_harvest_years.tsv"), {}
    for crop, inland in (("rice", 39456), ("wheat", 8458)):
        total = sum(int(r["kt"]) for r in years if r["area"] == "all without Manchuria" and r["crop"] == crop)
        for what, have, want in (("all", sum(int(r[crop + "_kt"]) for r in rows if r["group"] != "Manchuria"), total), ("interior", sum(int(r[crop + "_kt"]) for r in rows if r["group"] == "interior"), inland)):
            if rows and abs(have - want) > want * 0.001:
                wrong("china_harvests:", crop, what, have, "and not", want)
    for r in rows:
        said("china_harvests: " + r["province"], r, keys)
    for r in years:
        said(f"china_harvest_years {r['line']}", r, keys)
    for r in table("china_harvest_months.tsv"):
        w, days = f"china_harvest_months {r['line']}: {r['province']} {r['crop']}", [r[c] for c in ("sown", "transplanted", "harvest_from", "harvest_to") if r[c]]
        if any(not re.fullmatch(r"(0[1-9]|1[0-2])-[0-3]\d", d) for d in days) or (days[1:] if r["season"] == "winter" else days) != sorted(days[1:] if r["season"] == "winter" else days):
            wrong(w, "days", *days)
        seasons[r["province"], r["crop"]] = seasons.get((r["province"], r["crop"]), 0) + int(r["share"])
        said(w, r, keys)
    for r in rows:
        for crop in ("rice", "wheat"):
            if int(r[crop + "_kt"]) >= 100 and seasons.get((r["province"], crop), 0) != 100:
                wrong("china_harvest_months:", r["province"], crop, "adds up to", seasons.get((r["province"], crop), 0))


def said(where, r, keys):
    """A row's sources are keys of sources.tsv, and what rests on memory or on us alone is not better than low."""
    ks = [re.split(r"[:( ]", s.strip())[0] for s in r["source"].split(";")]
    for k in ks:
        if k not in keys | {"ours", "memory"}:
            wrong(where, "no such source:", k)
    if set(ks) <= {"ours", "memory"} and r["confidence"] != "low":
        wrong(where, "rests on memory or on us alone and is", r["confidence"])


def check_companies(types):
    """What the divisions of Asia are made of: every company known, its weapons known, and the sums near what division_types.tsv says."""
    companies = {r["company_type"]: r for f in (OOB + "company_types.tsv", "company_types.tsv") for r in table(f)}
    arms = {r["name"] for f in (OOB + "weapons.tsv", "weapons.tsv") for r in table(f)}
    cars = {r["name"] for f in (OOB + "vehicles.tsv", "vehicles.tsv") for r in table(f)}
    things = {r["id"]: r for r in table("equipment.tsv")}
    lists = lambda t: [(x.rsplit(":", 1)[0], int(x.rsplit(":", 1)[1])) for x in t.split(",") if x]
    ours, had = table("company_types.tsv"), set()
    for r in things.values():
        if r["battle_name"] and r["battle_name"] not in arms | cars or r["made"] and not r["made"].isdigit():
            wrong("equipment:", r["id"], r["battle_name"], r["made"])
    for r in ours:
        w, own, wheels = "company_types: " + r["company_type"], lists(r["weapons"]), lists(r["vehicles"])
        for n, _ in own:
            if n not in arms:
                wrong(w, "no such weapon:", n)
        for n, _ in wheels:
            if n not in cars:
                wrong(w, "no such vehicle:", n)
        if len(own) > 4 or len(wheels) > 3 or bool(own) == bool(wheels) or (r["branch"] in ("Tank", "Tankette", "ArmouredCar")) != bool(wheels):
            wrong(w, "at most four weapons or three vehicles, one or the other, and by its branch")
        if r["branch"] == "Artillery" and own[0][0] == "rifles" or r["branch"] == "AntiTank" and own[0][0] != "rifles":
            wrong(w, "the guns are not where the battle looks for them")
        if not int(r["men"]) <= int(r["establishment"]) or not r["source"]:
            wrong(w, "more men in the field than on paper, or no source")
        for x in r["equipment"].split():
            had.add(x.split(":")[0])
            if x.split(":")[0] not in things:
                wrong(w, "no such equipment:", x)
    if set(things) - had:
        print("equipment no company has:", *sorted(set(things) - had))
    made, used = {}, set()
    for r in table("company_layout.tsv"):
        if r["type"] not in types or r["company_type"] not in companies or not r["count"].isdigit():
            wrong("company_layout:", r["type"], r["company_type"], r["count"])
            continue
        q, n, m = companies[r["company_type"]], int(r["count"]), made.setdefault(r["type"], dict(men=0, guns=0, at_guns=0, tanks=0))
        used.add(r["company_type"])
        m["men"] += n * int(q["men"])
        m["tanks"] += n * sum(c for _, c in lists(q["vehicles"]))
        for g, c in lists(q["weapons"]):
            if re.search("Pak|anti-tank guns|Bofors|Type 94 guns", g):
                m["at_guns"] += n * c
            elif g[0].isdigit() and not re.search("mortar|discharger|anti-", g):
                m["guns"] += n * c
    for t, m in made.items():
        if not (0.15 if types[t]["armoured"] == "1" else 0.3) * int(types[t]["men"]) <= m["men"] <= int(types[t]["men"]):
            wrong("company_layout:", t, f"its companies have {m['men']} men, the division {types[t]['men']}")
        for k in ("guns", "at_guns", "tanks"):
            if abs(m[k] - int(types[t][k])) > max(6, int(types[t][k]) // 4):
                wrong("company_layout:", t, f"its companies bring {m[k]} {k}, division_types.tsv says {types[t][k]}")
    print(len(ours), "companies of Asia,", len(made), "divisions taken apart,", len(things), "weapons and vehicles by name")
    if {r["company_type"] for r in ours} - used:
        print("companies nobody has:", *sorted({r["company_type"] for r in ours} - used), sep="\n  ")


def nobody_twice(y, rows):
    """One man leads two formations only if one stands above the other, or if a note says "beside"."""
    by = {r["id"]: r for r in rows}
    posts = {}

    def above(i):
        out = []
        while i in by and by[i]["parent"] and by[i]["parent"] not in out:
            i = by[i]["parent"]
            out.append(i)
        return out
    for r in rows:
        if r["commander"]:
            posts.setdefault((r["nation"], r["commander"]), []).append(r["id"])
    for (n, man), ids in posts.items():
        for i, a in enumerate(ids):
            for b in ids[i + 1:]:
                if a not in above(b) and b not in above(a) and "beside" not in by[a]["note"] + by[b]["note"]:
                    wrong(f"units {y}: {man} ({n}) leads two that have nothing to do with each other:", a, b)


def check_books(kept):
    """What the books say of an army on a day (army_sums.tsv) beside what the rows here come to."""
    for r in table("army_sums.tsv"):
        if r["year"] not in ARMIES or r["what"] not in ("men", "divisions"):
            wrong("army_sums:", r["line"], r["year"], r["what"])
        if r["year"] not in kept:
            continue
        rows, men, types = kept[r["year"]]
        nations = r["nations"].split(";")
        near = [r2 for r2 in rows if r2["nation"] in nations and (not r["under"] or under(rows, r2["id"], r["under"].split(";")))]
        if r["what"] == "men":
            have = sum(int(types[u["type"]]["men"]) * int(u["strength_pct"]) // 100 for u in near if u["type"] in types)
        else:
            have = sum(u["level"] == "division" and "avalry" not in u["type"] and "uerrilla" not in u["type"] for u in near)
        share = 100 * have / int(r["number"])
        print(f"{r['year']} {r['nations'].split(';')[0]}{' ' + r['under'] if r['under'] else ''}: {have:,} {r['what']}, the books {int(r['number']):,} ({share:.0f} %)")
        if not int(r["least"]) <= share <= int(r["most"]):
            wrong(f"army_sums: {r['line']}: not between {r['least']} and {r['most']} per cent of", r["number"], r["source"])


def under(rows, i, tops):
    by = {r["id"]: r["parent"] for r in rows}
    while i:
        if i in tops:
            return True
        i = by.get(i, "")
    return False


def inside(ring_, x, z):
    odd = False
    for (x1, z1), (x2, z2) in zip(ring_, ring_[1:] + ring_[:1]):
        if (z1 > z) != (z2 > z) and x < (x2 - x1) * (z - z1) / (z2 - z1) + x1:
            odd = not odd
    return odd


def rim(ring_, x, z):
    """Kilometres to the ring."""
    k = math.cos(math.radians(z))
    best = 1e9
    for (x1, z1), (x2, z2) in zip(ring_, ring_[1:] + ring_[:1]):
        dx, dz = (x2 - x1) * k, z2 - z1
        px, pz = (x - x1) * k, z - z1
        f = max(0, min(1, (px * dx + pz * dz) / (dx * dx + dz * dz or 1)))
        best = min(best, math.hypot(px - f * dx, pz - f * dz))
    return best * 111


# Who may stand behind the Japanese front: war areas and forces that lived there.
BEHIND = "shn_ccv chn_slu chn_hc chn_g1 chn_g2 ccp_8 ccp_n4 ccp_ne chn_d128 kws_ag21 chn_ag24".split()


def sides(y):
    """In China each stands on the side of the front it should be on: the rows front_* of cuts.tsv, and fronts_1941.tsv."""
    rows = forces(y)
    fronts = [ring(c["points"]) for c in table("cuts.tsv") if c["id"].startswith("front_")] if y == "1939" else [ring(c["points"]) for c in table("fronts_1941.tsv")]
    if not rows or not fronts:
        return
    chinese = {"China", "Kwangsi", "Shansi and Suiyuan", "Yunnan", "Ningsia", "Tsinghai"}
    ours = theirs = 0
    for r in rows:
        x, z = float(r["lon"]), float(r["lat"])
        held = any(inside(f, x, z) for f in fronts)
        far = min(rim(f, x, z) for f in fronts)
        if r["nation"] in chinese:
            ours += 1
            if held and far > 25 and not under(rows, r["id"], BEHIND):
                wrong(f"units {y}: {r['id']} stands {far:.0f} km behind the Japanese front at", r["place"])
        elif r["nation"] == "Japan" and under(rows, r["id"], ["jpn_nc", "jpn_cc", "jpn_cea"]):
            theirs += 1
            if not held and far > 25:
                wrong(f"units {y}: {r['id']} stands {far:.0f} km before its own front at", r["place"])
    print(y, f"front in China: {ours} Chinese and {theirs} Japanese formations looked at")


def check_states():
    """Governments: every id, question and fact named is one that these tables or data/states know."""
    lands = {r["id"]: r for r in table("countries.tsv")}
    S, E = "states/", "../states/"
    acts, euro = table(S + "acts.tsv"), table(E + "acts.tsv")
    questions = {r["id"]: r for r in table(S + "questions.tsv")}
    asked = set(questions) | {r["id"] for r in table(E + "questions.tsv")}
    deeds = {r["id"] for r in acts + euro} | {r["id"] for r in table(E + "offers.tsv")}
    if len({r["id"] for r in acts}) != len(acts) or {r["id"] for r in acts} & {r["id"] for r in euro} or set(questions) & {r["id"] for r in table(E + "questions.tsv")}:
        wrong("states: an id twice, here or in data/states")

    def power(where, *ids):
        for i in ids:
            if i and i != "*" and i not in lands:
                wrong(where, "no such power:", i)

    def fact(where, text):                          # the words of parse() in src/states/load.cpp; a|b: one of them is enough
        for w in filter(None, re.split("[,|]", text)):          # a|b: one of the two
            w = w.lstrip("!")
            kind, _, of = w.partition(":")
            if not of:
                if w not in deeds:
                    wrong(where, "no such act:", w)
            elif kind in ("open", "tried", "settled", "held", "fought", "dropped", "march", "demand"):
                if of not in asked:
                    wrong(where, "no such question:", w)
            elif kind in ("war", "beaten", "losing", "broken", "word", "level", "lost", "short", "bread", "trains", "petrol", "army", "wary", "stands", "within", "anew", "siege"):
                power(where, *[x for x in of.split("-") if not x.isdigit()])
                if kind in ("lost", "level", "bread", "trains", "petrol", "army") and not re.fullmatch(r"[A-Z]+-\d+", of):
                    wrong(where, "without a number:", w)
                if kind == "wary" and not re.fullmatch(r"[A-Z]+-[A-Z]+-\d+", of) or kind in ("word", "stands") and not re.fullmatch(r"[A-Z]+-[A-Z]+", of):
                    wrong(where, "between whom:", w)
            elif kind == "since":
                if of.rpartition("-")[0] not in deeds:
                    wrong(where, "no such act:", w)
            elif kind not in ("from", "season", "said"):
                wrong(where, "a word nobody knows:", w)
    for r in acts:
        w = "acts: " + r["id"]
        power(w, r["power"], r["against"])
        fact(w, r["needs"]), fact(w, r["like"])
        if r["do"] not in ("mark", "dated", "claim", "vouch", "join", "own", "choose"):
            wrong(w, r["do"])
        for q in r["about"].split(",") if r["do"] == "claim" else []:
            if q.startswith("on:"):
                power(w, q[3:])
            elif q not in asked:
                wrong(w, "no such question:", q)
        if r["do"] in ("vouch", "join"):
            power(w, *r["about"].split(","))
        if not re.fullmatch(r"19\d\d-\d\d", r["month"]) or not r["aim"].isdigit():
            wrong(w, r["month"], r["aim"])
    for q in questions.values():
        power("questions: " + q["id"], q["claimant"], q["target"])
    for r in table(S + "stakes.tsv"):
        power("stakes", r["power"], r["question"][3:] if r["question"].startswith("on:") else "")
        if not r["question"].startswith("on:") and r["question"] not in asked:
            wrong("stakes: no such question:", r["question"])
    seen = {r["id"] for r in table(S + "powers.tsv")} | {r["id"] for r in table(E + "powers.tsv")}
    for r in table(S + "powers.tsv"):
        power("powers", r["id"], *r["leans"].split(), *[a.split(":")[0] for a in r["alarm"].split()])
    for f, cols in (("promises", ("by", "to")), ("leaders", ("power",)), ("grounds", ("power", "about")), ("troubles", ("power",)), ("shifts", ("power", "about")), ("laws", ("power",)), ("movements", ("land", "master"))):
        for r in table(S + f + ".tsv"):
            power(f"{f} {r['line']}", *[r[c] for c in cols])
            fact(f"{f} {r['line']}", r.get("needs", "")), fact(f"{f} {r['line']}", r["event"] if f == "shifts" else "")
    for r in table(S + "done.tsv"):
        fact("done", r["fact"])
        if r["day"] > "1939-09-01":
            wrong("done:", r["fact"], r["day"])
    for r in table("facts.tsv"):
        if not re.fullmatch(r"19\d\d-\d\d", r["month"]) or not r["by"] or not r["text"].endswith("."):
            wrong("facts:", r["month"], r["by"])
        if r["place"]:
            place("facts", dict(zip(("lon", "lat"), r["place"].split()), line=r["line"]))
    print(len(acts), "acts,", len(questions), "questions,", len(table(S + "powers.tsv")), "governments,", len(table("facts.tsv")), "rows of the record")


WORDS = dict(surface="metalled gravel track sand", what="capital port rail oil oasis fort garrison airfield", water="none little enough much",
             kind={"wells.tsv": "well cistern spring pipe oasis salt none", "oil.tsv": "field pipeline refinery station depot", "airfields.tsv": "airfield seaplane"})


def check_supply():
    """What supply lives on beyond Europe's chart: towns, harbours, railways, roads, water, oil, airfields."""
    lands = {r["id"]: r for r in table("countries.tsv")}
    names = {r["name_1939"] or r["name"] for r in lands.values()} | {r["name"] for r in lands.values()}
    for f, key in (("towns.tsv", "name land"), ("ports.tsv", "base"), ("rail.tsv", "land line"), ("roads.tsv", "id"), ("wells.tsv", "name"), ("oil.tsv", "kind name"), ("airfields.tsv", "name nation")):
        rows, seen = table(f), set()
        for r in rows:
            w, k = f"{f} {r['line']}", tuple(r[c] for c in key.split())
            if k in seen:
                wrong(w, "twice:", *k)
            seen.add(k)
            if "land" in r and (r["land"] not in lands or lands[r["land"]]["kind_1939"] == "none"):
                wrong(w, "no such country:", r["land"])
            if "nation" in r and r["nation"] not in names:
                wrong(w, "no such country:", r["nation"])
            for c, words in WORDS.items():
                words = words.get(f, "") if c == "kind" else words
                if words and c in r and not set(filter(None, r[c].split(";"))) <= set(words.split()):
                    wrong(w, "a word nobody knows:", r[c])
            if "size" in r and r["size"] not in "12345":
                wrong(w, "size", r["size"])
            for c in "people_1936 people_1939 tons_day tons_day_war tons_1938 capacity gauge_mm tracks".split():
                if r.get(c) and not r[c].isdigit():
                    wrong(w, c, r[c])
            if "points" not in r:
                place(f, r)
                continue
            line = ring(r["points"])
            for p in line:
                place(f, dict(lon=p[0], lat=p[1], line=r["line"]))
            for p, q in zip(line, line[1:]):
                far = 111 * ((p[1] - q[1]) ** 2 + ((p[0] - q[0]) * math.cos(math.radians(p[1]))) ** 2) ** 0.5
                if far > 500:
                    wrong(w, f"a leap of {far:.0f} km:", *p, *q)
            if (len(line) < 2) != (r.get("kind") in ("field", "refinery", "station", "depot")) or len(set(line)) != len(line):
                wrong(w, "too few or too many points, or one twice")
        print(len(rows), f[:-4], end=", " if f != "airfields.tsv" else " beyond Europe's chart\n")


def supply_on_land(outline, shapes):
    """Every town, harbour, well, airfield and point of a line stands on land, towns on that of their country."""
    from shapely.geometry import shape, Point
    owner = {r["adm1"]: r for r in table("owners.tsv")}
    cut = {u for c in table("cuts.tsv") for u in c["adm1"].split(";")}
    for f in "towns ports rail roads wells oil airfields".split():
        for r in table(f + ".tsv"):
            for x, z in ring(r["points"]) if "points" in r else [(float(r["lon"]), float(r["lat"]))]:
                near = []
                for code, b, s in outline:
                    if b[0] - 0.1 <= x <= b[2] + 0.1 and b[1] - 0.1 <= z <= b[3] + 0.1:
                        g = shapes.get(code) or shapes.setdefault(code, shape(s.__geo_interface__).buffer(0))
                        near.append((g.distance(Point(x, z)), code))
                d, code = min(near, default=(9, ""))
                if d > 0.05:
                    print(f"note: {f} {r['line']}: {r.get('name') or r.get('base') or r.get('line')} lies {'far out' if d == 9 else f'{d * 111:.0f} km'} at sea:", x, z)
                elif f in ("towns", "ports") and r["land"] not in {owner[c]["owner_1939"] for e, c in near if e < 0.05} and code not in cut:
                    print(f"note: {f} {r['line']}: {r.get('name') or r.get('base')} is given to {r['land']}, the map says {owner[code]['owner_1939']}")


def on_land(args):
    """Whose land every formation stands on: its nation's, or land that nation holds, protects or occupies."""
    import shapefile
    from shapely.geometry import shape, Point, Polygon, LineString
    lands = {r["id"]: r for r in table("countries.tsv")}
    name = {}
    for r in lands.values():
        name[r["name"]] = name[r["name_1939"] or r["name"]] = r["id"]
    owner = {r["adm1"]: r for r in table("owners.tsv")}
    cut = [(c, Polygon(ring(c["points"])).buffer(0) if c["form"] == "area" else LineString(ring(c["points"])).buffer(float(c["width_km"]) / 111)) for c in table("cuts.tsv")]
    outline = [(s.record["adm1_code"], s.shape.bbox, s.shape) for s in shapefile.Reader(os.path.join(args.ne, "ne_10m_admin_1_states_provinces.shp"), encoding="utf-8").iterShapeRecords()]
    shapes = {}
    for y in ARMIES:
        e = ERA[y]
        def chain(i):
            out = [i]
            while lands[i]["under_" + e]:
                i = lands[i]["under_" + e]
                out.append(i)
            return out
        for r in forces(y):
            x, z = float(r["lon"]), float(r["lat"])
            best, near = None, 0.15                       # ports may lie beside a coarse coast
            for code, b, s in outline:
                if b[0] - near <= x <= b[2] + near and b[1] - near <= z <= b[3] + near:
                    g = shapes.setdefault(code, None) or shapes.__setitem__(code, shape(s.__geo_interface__).buffer(0)) or shapes[code]
                    d = g.distance(Point(x, z))
                    if d <= near and (best is None or d < best[0]):
                        best = (d, code)
            if not best:
                wrong(f"units {y}: {r['id']} stands in the sea at", r["lon"], r["lat"])
                continue
            o = owner[best[1]]
            who, held = o["owner_" + e], o["holder_" + e]
            for c, area in cut:
                if any(u == best[1] or u[-1] == "*" and best[1].startswith(u[:-1]) for u in c["adm1"].split(";")) and area.contains(Point(x, z)) and (c["owner_" + e] or c["holder_" + e]):
                    who, held = c["owner_" + e] or who, c["holder_" + e] or ("" if c["owner_" + e] else held)
            me = name[r["nation"]]
            if "CN" == (lands[who]["group"] or who) == (lands[me]["group"] or me) and not held:
                continue                                       # China's powers let each other in, or marched in
            if me not in chain(who) + chain(held or who) and who not in chain(me) and not (chain(who)[-1] == chain(me)[-1]):
                print(f"note: units {y}: {r['id']} ({r['nation']}) stands on land of {lands[who]['name']}", f"held by {held}" if held else "")
    supply_on_land(outline, shapes)


def draw(args):
    import shapefile
    from PIL import Image, ImageDraw
    from shapely.geometry import shape, Polygon, LineString, box
    lands = {r["id"]: r["colour"] for r in table("countries.tsv")}
    cut = table("cuts.tsv")
    owner = {r["adm1"]: r for r in table("owners.tsv")}
    w, s, e, n = args.box
    wide, high = args.wide, int(args.wide * (n - s) / (e - w))
    img = Image.new("RGB", (wide, high), (200, 214, 222))
    d = ImageDraw.Draw(img)
    at = lambda p: ((p[0] - w) / (e - w) * wide, (n - p[1]) / (n - s) * high)

    def fill(g, who, holder):
        for part in getattr(g, "geoms", [g]):
            if part.geom_type != "Polygon" or part.area < 1e-5:
                continue
            hexed = lands.get(who) or "%06x" % (hash(who) & 0x7f7f7f | 0x606060)
            pts = [at(p) for p in part.exterior.coords]
            d.polygon(pts, fill="#" + hexed if who else "#ffffff", outline="#70706c")
            if holder:
                mask = Image.new("1", (wide, high))
                ImageDraw.Draw(mask).polygon(pts, fill=1)
                for x in range(-high, wide, 6):
                    lines.line((x, high, x + high, 0), fill=0)
                stripes = Image.new("RGB", (wide, high), "#" + (lands.get(holder) or "a02020"))
                pattern = Image.new("1", (wide, high))
                pd = ImageDraw.Draw(pattern)
                for x in range(-high, wide, 6):
                    pd.line((x, high, x + high, 0), fill=1, width=2)
                from PIL import ImageChops
                img.paste(stripes, (0, 0), ImageChops.logical_and(mask, pattern))
    lines = ImageDraw.Draw(Image.new("1", (1, 1)))
    view = box(w, s, e, n)
    for sr in shapefile.Reader(os.path.join(args.ne, "ne_10m_admin_1_states_provinces.shp"), encoding="utf-8").iterShapeRecords():
        b = sr.shape.bbox
        if b[0] > e or b[2] < w or b[1] > n or b[3] < s:
            continue
        g, r = shape(sr.shape.__geo_interface__).buffer(0).intersection(view), owner[sr.record["adm1_code"]]
        pieces = [(g, r["owner_" + args.year], r["holder_" + args.year])]
        for c in cut:
            if not any(c2 == r["adm1"] or c2[-1] == "*" and r["adm1"].startswith(c2[:-1]) for c2 in c["adm1"].split(";")):
                continue
            if not (c["owner_" + args.year] or c["holder_" + args.year]):
                continue
            pts = ring(c["points"])
            area = Polygon(pts).buffer(0) if c["form"] == "area" else LineString(pts).buffer(float(c["width_km"]) / 111)
            new = []
            for q, o, h in pieces:
                inside = q.intersection(area)
                if inside.is_empty:
                    new.append((q, o, h))
                    continue
                new += [(q.difference(area), o, h), (inside, c["owner_" + args.year] or o, c["holder_" + args.year] or ("" if c["owner_" + args.year] else h))]
            pieces = new
        for p in pieces:
            fill(*p)
    for r in table("places.tsv") + table("countries.tsv"):
        x, y = at((float(r["lon"]), float(r["lat"])))
        if 0 < x < wide and 0 < y < high:
            d.ellipse((x - 2, y - 2, x + 2, y + 2), fill="#202020")
            d.text((x + 4, y - 5), r["id"], fill="#202020")
    for r in forces(args.year):
        x, y = at((float(r["lon"]), float(r["lat"])))
        if 0 < x < wide and 0 < y < high:
            k = {"division": 5, "brigade": 3, "battalion": 2}.get(r["level"], 1)
            d.rectangle((x - k - 1, y - k, x + k + 1, y + k), fill="#" + next((c["colour"] for c in table("countries.tsv") if r["nation"] in (c["name"], c["name_1939"])), "ffffff"), outline="#101010")
    img.save(args.png)


if __name__ == "__main__":
    a = argparse.ArgumentParser()
    a.add_argument("--png"), a.add_argument("--ne"), a.add_argument("--year", default="1939")
    a.add_argument("--box", nargs=4, type=float, default=(-180, -60, 180, 84)), a.add_argument("--wide", type=int, default=1600)
    a = a.parse_args()
    check()
    check_forces()
    check_states()
    check_supply()
    if a.ne:
        on_land(a)
    if a.png:
        draw(a)
    print("all is well" if not bad else f"{bad} faults")
    sys.exit(bad > 0)
