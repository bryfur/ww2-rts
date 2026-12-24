#!/usr/bin/env python3
"""Download the map's source data. Safe to stop and run again: finished files are kept.

    fetch.py DEST [dem30|dem90|cover|vectors|geonames|rail|motorways|osm|history|weather ...]

Only the standard library is used, so this runs on a bare machine.
"""
import json, os, sys, time, urllib.parse, urllib.request
from concurrent.futures import ThreadPoolExecutor

LAT0, LAT1, LON0, LON1 = 34, 72, -25, 60          # the map's extent (docs/design.md, section 4)
if "--window" in sys.argv:                           # --window SOUTH,NORTH,WEST,EAST: another part of the earth, heights and cover only
    i = sys.argv.index("--window")
    LAT0, LAT1, LON0, LON1 = map(int, sys.argv[i + 1].split(","))
    del sys.argv[i:i + 2]
DATE = "1939-09-01"

NE = "https://naciscdn.org/naturalearth/10m/"
NE_FILES = ["cultural/ne_10m_populated_places", "cultural/ne_10m_railroads", "cultural/ne_10m_roads",
            "cultural/ne_10m_admin_0_countries", "physical/ne_10m_land", "physical/ne_10m_lakes",
            "physical/ne_10m_lakes_europe", "physical/ne_10m_rivers_lake_centerlines",
            "physical/ne_10m_rivers_europe", "physical/ne_10m_geography_regions_polys",
            "physical/ne_10m_geography_marine_polys", "cultural/ne_10m_admin_1_states_provinces"]
OHM = "https://overpass-api.openhistoricalmap.org/api/interpreter"


def get(url, path, data=None, tries=6, timeout=120):
    """Fetch url to path atomically. Returns bytes written, 0 if present, None if the server has no such file."""
    if os.path.exists(path):
        return 0
    for i in range(tries):
        try:
            req = urllib.request.Request(url, data=data, headers={"User-Agent": "map-fetch/1"})
            with urllib.request.urlopen(req, timeout=timeout) as r, open(path + ".part", "wb") as f:
                want, n = r.headers.get("Content-Length"), 0
                while chunk := r.read(1 << 20):
                    f.write(chunk)
                    n += len(chunk)
            if want and int(want) != n:
                raise IOError(f"short read {n} of {want}")
            os.replace(path + ".part", path)
            return n
        except urllib.error.HTTPError as e:
            if e.code in (403, 404):
                return None
            err = e
        except Exception as e:
            err = e
        time.sleep(2 ** i)
    raise RuntimeError(f"{url}: {err}")


def many(name, jobs, workers):
    t0, done, size, absent, failed = time.time(), 0, 0, [], []

    def one(job):
        try:
            return job, get(*job)
        except Exception as e:
            return job, e
    with ThreadPoolExecutor(workers) as ex:
        for job, r in ex.map(one, jobs):
            done += 1
            if r is None:
                absent.append(os.path.basename(job[1]))
            elif isinstance(r, Exception):
                failed.append(str(r))
            else:
                size += r
            if done % 50 == 0 or done == len(jobs):
                dt = time.time() - t0
                print(f"{name} {done}/{len(jobs)}  {size/1e9:.1f} GB  {size/1e6/dt:.0f} MB/s", flush=True)
    print(f"{name}: {len(absent)} not on the server, {len(failed)} failed", *failed[:5], sep="\n  ", flush=True)
    return not failed


def dem(dest, res):
    """Copernicus GLO-30 or GLO-90. The server's own list says which tiles exist (open sea has none)."""
    d = f"{dest}/dem{res}"
    os.makedirs(d, exist_ok=True)
    base = f"https://copernicus-dem-{res}m.s3.amazonaws.com/"
    get(base + "tileList.txt", d + "/tileList.txt")
    arc = {30: 10, 90: 30}[res]
    have = set(open(d + "/tileList.txt").read().split())
    jobs = []
    for la in range(LAT0, LAT1):
        for lo in range(LON0, LON1):
            n = (f"Copernicus_DSM_COG_{arc}_{'N' if la >= 0 else 'S'}{abs(la):02d}_00_"
                 f"{'E' if lo >= 0 else 'W'}{abs(lo):03d}_00_DEM")
            if n in have:
                jobs.append((f"{base}{n}/{n}.tif", f"{d}/{'E' if lo >= 0 else 'W'}{abs(lo):03d}N{la:02d}.tif"))
    return many(f"dem{res}", jobs, 32)


def cover(dest):
    d = dest + "/cover"
    os.makedirs(d, exist_ok=True)
    jobs = []
    for la in range(LAT0 // 3 * 3, LAT1, 3):
        for lo in range(LON0 // 3 * 3, LON1, 3):
            t = f"N{la:02d}{'E' if lo >= 0 else 'W'}{abs(lo):03d}"
            jobs.append(("https://esa-worldcover.s3.eu-central-1.amazonaws.com/v200/2021/map/"
                         f"ESA_WorldCover_10m_2021_v200_{t}_Map.tif", f"{d}/{t}.tif"))
    return many("cover", jobs, 24)


def ohm(query, path):
    get(OHM, path, data=urllib.parse.urlencode({"data": query}).encode(), timeout=600)
    return json.load(open(path))["elements"]


def vectors(dest):
    d = dest + "/vectors"
    os.makedirs(d, exist_ok=True)
    ok = many("naturalearth", [(NE + f + ".zip", f"{d}/{os.path.basename(f)}.zip") for f in NE_FILES], 6)
    # OpenHistoricalMap: every country that existed on the start date. Dates may be a year or a month only.
    box = f"({LAT0-6},{LON0-3},{LAT1+2},{LON1+8})"
    tags = ohm(f'[out:json][timeout:300];relation["boundary"="administrative"]["admin_level"="2"]{box};out tags;',
               d + "/ohm_countries_tags.json")

    def alive(t):
        s, e = t.get("start_date", "0000"), t.get("end_date", "9999")
        return s <= DATE and (e + "-99-99")[:10] >= DATE
    ids = [e["id"] for e in tags if alive(e["tags"])]
    print("countries alive on", DATE, len(ids))
    ohm(f"[out:json][timeout:600];relation(id:{','.join(map(str, ids))});out geom;", d + "/ohm_countries.json")
    # And every version of every state from 1936 on, for areas.py.
    ids = [e["id"] for e in tags if e["tags"].get("start_date", "0000") <= DATE and e["tags"].get("end_date", "9999") > "1935-12-31"]
    ohm(f"[out:json][timeout:600];relation(id:{','.join(map(str, ids))});out geom;", d + "/ohm_states.json")
    return ok


def geonames(dest):
    """Towns, and their names in other languages (GeoNames, CC BY 4.0)."""
    return many("geonames", [("https://download.geonames.org/export/dump/" + f, f"{dest}/vectors/{f}")
                             for f in ("cities1000.zip", "alternateNamesV2.zip")], 2)


def rail(dest):
    """Rail lines with dates, from OpenHistoricalMap, in strips."""
    def strip(lo):
        ohm(f'[out:json][timeout:600];way["railway"~"^(rail|narrow_gauge|disused|abandoned)$"]'
            f'({LAT0},{lo},{LAT1},{lo+5});out tags geom;', f"{dest}/vectors/ohm_rail_{lo}.json")
        print("rail strip", lo, flush=True)
    with ThreadPoolExecutor(3) as ex:
        list(ex.map(strip, range(LON0, LON1, 5)))
    return True


def motorways(dest):
    """Autobahn, autostrade and the few others, with dates, from OpenHistoricalMap."""
    ohm(f'[out:json][timeout:600];way["highway"="motorway"]({LAT0},{LON0},{LAT1},{LON1});out tags geom;', dest + "/vectors/ohm_motorways.json")
    return True


# Today's network from OpenStreetMap, as Geofabrik cuts it (ODbL). About 42 GB; only the parts net.cpp needs are kept.
GEOFABRIK = ["europe-latest", *(f"russia/{r}-fed-district-latest" for r in ("central", "northwestern", "volga", "south", "north-caucasus", "crimean")), "russia/kaliningrad-latest",
             *(f"asia/{c}-latest" for c in ("armenia", "azerbaijan", "lebanon", "syria", "iraq", "iran", "kazakhstan")),
             *(f"africa/{c}-latest" for c in ("morocco", "algeria", "tunisia"))]


GEOFABRIK_ASIA = [*(f"asia/{c}-latest" for c in ("china", "japan", "taiwan", "south-korea", "north-korea", "mongolia", "myanmar", "thailand", "vietnam", "laos", "cambodia", "malaysia-singapore-brunei", "philippines", "indonesia", "east-timor", "india",
                                             "bangladesh", "sri-lanka", "nepal", "bhutan", "pakistan")), "russia/far-eastern-fed-district-latest"]


def osm_asia(dest):
    """The same for the second chart, 12 GB; Siberia and Central Asia are left out."""
    os.makedirs(dest + "/osm-asia", exist_ok=True)
    return many("osm-asia", [(f"https://download.geofabrik.de/{f}.osm.pbf", f"{dest}/osm-asia/{os.path.basename(f)}.osm.pbf") for f in GEOFABRIK_ASIA], 1)


def osm(dest):
    os.makedirs(dest + "/osm-europe", exist_ok=True)
    return many("osm", [(f"https://download.geofabrik.de/{f}.osm.pbf", f"{dest}/osm-europe/{os.path.basename(f)[:-7]}.osm.pbf") for f in GEOFABRIK], 1)


def history(dest):
    """What tells 1939 from today: dams with their years, land use then and now, built-up ground in 1975, peat, all places, people of the time."""
    d = dest + "/history"
    os.makedirs(d, exist_ok=True)
    ghs = "https://jeodpp.jrc.ec.europa.eu/ftp/jrc-opendata/GHSL/GHS_BUILT_S_GLOBE_R2023A/GHS_BUILT_S_E1975_GLOBE_R2023A_54009_100/V1-0/GHS_BUILT_S_E1975_GLOBE_R2023A_54009_100_V1_0.zip"
    ok = many("history", [("https://ndownloader.figshare.com/files/47913754", d + "/gdw.zip"), (ghs, d + "/ghs1975.zip"),
                          ("https://archive.researchdata.leeds.ac.uk/251/6/Europe.zip", d + "/peat_europe.zip"),
                          ("https://download.geonames.org/export/dump/allCountries.zip", d + "/allCountries.zip"),
                          ("https://download.pangaea.de/dataset/921846/files/hildap_vGLOB-1.0-f_netcdf.zip", d + "/hilda.zip")], 3)
    import zipfile
    with zipfile.ZipFile(d + "/ghs1975.zip") as z:
        z.extract(next(n for n in z.namelist() if n.endswith(".tif")), d)
    print("now in the container: tools/map/hilda.sh", d)
    # People 1925-1950, country by country: the service gives up on larger questions.
    c = dict(pl=36, de=183, fr=142, gb=145, it=38, es=29, pt=45, nl=55, be=31, lu=32, ch=39, at=40, cz=213, sk=214, hu=28, ro=218, bg=219, rs=403, hr=224, si=215, ba=225, mk=221, al=222,
             gr=41, tr=43, ua=212, by=184, ru=159, lt=37, lv=211, ee=191, fi=33, se=34, no=20, dk=35, ie=27, md=217, ge=230, am=399, az=227, me=236, xk=1246)
    f = d + "/wikidata_people.tsv"
    if not os.path.exists(f):
        with open(f + ".part", "w") as o:
            for k, q in c.items():
                ask = (f"SELECT ?i ?n ?y ?c WHERE {{ ?i wdt:P17 wd:Q{q}; p:P1082 ?s. ?s pq:P585 ?d; ps:P1082 ?n. BIND(YEAR(?d) AS ?y) "
                       "FILTER(?y >= 1925 && ?y <= 1950) ?i wdt:P625 ?c. }")
                for turn in range(5):
                    try:
                        r = urllib.request.Request("https://query.wikidata.org/sparql", data=urllib.parse.urlencode({"query": ask}).encode(),
                                                   headers={"User-Agent": "map-fetch/1", "Accept": "text/tab-separated-values"})
                        rows = urllib.request.urlopen(r, timeout=75).read().decode().split("\n")[1:]
                        o.writelines(f"{k}\t{l}\n" for l in rows if l)
                        break
                    except Exception as e:
                        print("wikidata", k, e, flush=True)
                        time.sleep(20 * (turn + 1))
                time.sleep(2)
        os.replace(f + ".part", f)
    # The same by the number a place has at GeoNames: sure of the place, where the way above may take a district for its town.
    f = d + "/wikidata_ids.tsv"
    if not os.path.exists(f):
        ids = []
        with zipfile.ZipFile(d + "/allCountries.zip") as z:
            for row in io.TextIOWrapper(z.open("allCountries.txt"), encoding="utf-8"):
                c = row.split("\t")
                if c[6] == "P" and int(c[14] or 0) >= 15000 and 34 < float(c[4]) < 72 and -25 < float(c[5]) < 60:
                    ids.append(c[0])
        with open(f + ".part", "w") as o:
            for k in range(0, len(ids), 250):
                ask = ("SELECT ?g ?i ?n ?y WHERE { VALUES ?g { %s } ?i wdt:P1566 ?g; p:P1082 ?s. ?s pq:P585 ?d; ps:P1082 ?n. BIND(YEAR(?d) AS ?y) "
                       "FILTER(?y >= 1925 && ?y <= 1950) }" % " ".join(f'"{i}"' for i in ids[k:k + 250]))
                for turn in range(5):
                    try:
                        r = urllib.request.Request("https://query.wikidata.org/sparql", data=urllib.parse.urlencode({"query": ask}).encode(),
                                                   headers={"User-Agent": "map-fetch/1", "Accept": "text/tab-separated-values"})
                        for l in urllib.request.urlopen(r, timeout=75).read().decode().split("\n")[1:]:
                            if l:
                                g, i, n, y = l.split("\t")
                                o.write("\t".join([g.strip('"'), i.rsplit("/", 1)[-1].strip(">"), n, y]) + "\n")
                        break
                    except Exception as e:
                        print("wikidata", k, e, flush=True)
                        time.sleep(20 * 2 ** turn)
                time.sleep(2)
        os.replace(f + ".part", f)
    return ok


def weather(dest):
    """Daily means of the Twentieth Century Reanalysis, version 3, 1939-1945 (public domain). One file at a time."""
    os.makedirs(dest + "/weather", exist_ok=True)
    base = "https://downloads.psl.noaa.gov/Datasets/20thC_ReanV3/Dailies/"
    names = ["accumsSI/apcp", "2mSI/air.2m", "2mSI/tmin.2m", "cldLyrSI/tcdc.lowcld", "accumsSI/snod", "subsfcSI/soilw", "10mSI/uwnd.10m", "10mSI/vwnd.10m"]
    return many("weather", [(f"{base}{n}.{y}.nc", f"{dest}/weather/{n.split('/')[1]}.{y}.nc") for y in range(1939, 1946) for n in names], 1)


if __name__ == "__main__":
    dest, what = sys.argv[1], sys.argv[2:] or ["vectors", "geonames", "rail", "motorways", "osm", "history", "weather", "dem90", "cover", "dem30"]
    ok = True
    for w in what:
        ok &= {"dem30": lambda: dem(dest, 30), "dem90": lambda: dem(dest, 90),
               "cover": lambda: cover(dest), "vectors": lambda: vectors(dest),
               "motorways": lambda: motorways(dest), "osm": lambda: osm(dest), "osm-asia": lambda: osm_asia(dest), "history": lambda: history(dest), "weather": lambda: weather(dest),
               "geonames": lambda: geonames(dest), "rail": lambda: rail(dest)}[w]()
    sys.exit(not ok)
