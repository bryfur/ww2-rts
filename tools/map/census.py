#!/usr/bin/env python3
"""People of German towns from the census of 17 May 1939: census.py --text DIR --places allCountries.zip --out data/map/census_1939.tsv

DIR holds 1940-17.col, 1940-02.col and 1939-17-18.col: the text of three supplements to "Wirtschaft und Statistik" (Statistisches Reichsamt; final result, preliminary
result, people present; all communities of 10,000 and more in the Reich of May 1939 with Austria and the Sudetenland, without Memel), column by column, as
tools/map/columns.py writes it. From www.statistischebibliothek.de, DEHeft_mods_00032916, 00032928, 00032927. Figures are facts and free.
The text comes from a scan and has slips, so a figure counts if two of the three books agree to a tenth, or the men are about half of the people."""
import argparse, collections, difflib, io, re, unicodedata, zipfile


def plain(s):
    s = re.sub(r"\ba\.?\s*f?/?S\.?.*$", " ", s)
    s = re.sub(r"\b(ob|unter|Allg.u|Westf|Schles|OS|Rhl|Havel|Pr|Warthe)\b\.?.*$", " ", s)
    s = re.sub(r"\(.*?\)|\b(Stadt|Seestadt|Markt|Bad|Hauptstadt)\b", " ", s)
    s = re.sub(r"\b(a|i|an|am|im|in|d|der|b|bei)\b\.?\s*(d\.)?\s*/?\s*[A-ZÄÖÜ][\w.]*.*$", " ", s)
    s = s.lower().replace("ß", "ss").replace("ä", "ae").replace("ö", "oe").replace("ü", "ue")
    s = unicodedata.normalize("NFD", s)
    return re.sub(r"[^a-z]", "", s)


def numbers(s):
    """The first two figures of a row (people, men), or None. The thousands may stand apart."""
    t = re.findall(r"\d+", s.translate(str.maketrans({"·": "", "'": "", "!": " ", "|": " ", "I": " ", "/": " ", "l": "1", "O": "0", ".": " "})))
    for i in range(min(len(t), 6)):                             # the first book begins with the people, the others with area and households
        for a in (1, 2, 3):
            q = t[i:i + a]
            if len(q) < a or any(len(x) != 3 for x in q[1:]) or (a > 1 and len(q[0]) > 3): continue
            n = int("".join(q))
            for b in (1, 2):
                r = t[i + a:i + a + b]
                if len(r) < b or any(len(x) != 3 for x in r[1:]): continue
                m = int("".join(r))
                if 9000 <= n < 5e6 and 0.40 < m / n < 0.66: return n, m
                if 4000 <= n < 3e6 and 0.8 < m / n < 1.3 and i + a + b == len(t): return n + m, n                  # only men and women can be read
    return None


def book(path):
    out, cities, town, carry = {}, set(), False, ""
    for l in open(path, encoding="utf-8"):
        s = l.strip()
        if re.fullmatch(r"\W*(Stadtkreise?|Kreisfreie St.dte)\W*\d?\W*", s): town = True; continue
        if re.match(r"\W*(Landkreise?|Landkr|Reg\.|Regierungsb|Provinz|Kreise|Amtshaupt)", s): town = False; carry = ""; continue
        m = re.match(r"^((?:\d[\s&*]?){1,4}|[^\w]{1,3}\s|\w?[~)\]]+\s)?\s*([A-ZÄÖÜ][^\d]*?)\s*[^\wäöüß]*\s*(\d.*|[lJ]{1,2}\s?\d.*)?$", s)
        if not m: carry = ""; continue
        mark, name, rest = (m[1] or "").strip(), re.split(r"\s*[.•„“”\"»·']\s*[.•„“”\"»·']|\s{3,}", m[2])[0].strip(" .,„“•·'"), m[3]
        if name.startswith("Stkr"): town = True; name = re.sub(r"^Stkr\.?\s*", "", name)
        elif name.startswith("Lkr"): town = False; continue
        parish = bool(re.match(r"Ge[mr]n?\s*[.,]", m[2])) or "Stadt" in m[2] or bool(carry)
        name = re.sub(r"^Ge[mr]n?\s*[.,]\s*", "", name)
        if carry: name = carry + ("" if carry.endswith("\x00") else " ") + name; name = name.replace("\x00", "")
        q = numbers(rest) if rest else None
        if not q:
            end = m[2].rstrip()
            carry = name + ("\x00" if end.endswith("-") else "") if rest is None and len(name) > 3 and end.endswith((",", "-")) else ""
            continue
        carry = ""
        if mark and not town and not parish: continue           # a rural district
        k = plain(name)
        if len(k) > 2 and (k not in out or (parish and k not in cities and not town)): out[k] = q[0]
        if parish or town: cities.add(k)
    return out, cities


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--text", required=True), p.add_argument("--places", required=True), p.add_argument("--out", required=True)
    a = p.parse_args()
    books = [book(f"{a.text}/{b}.col") for b in ("1940-17", "1940-02", "1939-17-18")]
    town = set().union(*(c for b, c in books))
    books = [{k: v for k, v in b.items() if k in c or k not in town} for b, c in books]
    print([len(b) for b in books], "rows read")
    # One figure for a name: the final one if another agrees with it, else what two agree on, else the final one alone.
    figure, sure = {}, {}
    for k in set().union(*books):
        v = [b.get(k) for b in books]
        w = [x for x in v if x]
        pairs = [x for x in w if sum(abs(x - y) < 0.1 * x for y in w) > 1]
        figure[k], sure[k] = (pairs or w)[0], bool(pairs)
    places = []
    with zipfile.ZipFile(a.places) as z:
        for row in io.TextIOWrapper(z.open("allCountries.txt"), encoding="utf-8"):
            c = row.split("\t")
            if c[6] != "P" or c[7] in ("PPLX", "PPLH", "PPLQ", "PPLW", "PPLCH"): continue
            la, lo, n = float(c[4]), float(c[5]), int(c[14] or 0)
            if n < 4000 or not (45.8 < la < 55.4 and 5.7 < lo < 23) or c[8] not in ("DE", "AT", "PL", "CZ", "RU"): continue
            places.append((n, lo, la, c[1], [c[1]] + c[3].split(",")))
    places.sort(reverse=True)
    used, rows = {}, []
    for n, lo, la, name, names in places:
        keys = [plain(x) for x in names]
        hit = next((k for k in keys if k in figure and k not in used), None)
        if not hit: continue
        if hit not in town and not 0.15 < figure[hit] / n < 1.2: continue          # a district, most likely
        used[hit] = name
        rows.append((name, lo, la, figure[hit], sure[hit], n))
    with open(a.out, "w", encoding="utf-8") as f:
        f.write("# People of the communities of 10,000 and more in the German Reich (with Austria and the Sudetenland) by the census of 17 May 1939. Written by tools/map/census.py\n"
                "# from Wirtschaft und Statistik, 20. Jahrgang 1940, Sonderbeilage 17 (final result) and two earlier ones; names and places from GeoNames (CC BY 4.0).\nname\tlon\tlat\tpeople\tsource\n")
        for name, lo, la, m, ok, n in rows:
            if m / n < (2.2 if ok else 1.5): f.write(f"{name}\t{lo}\t{la}\t{m}\tcensus of 17 May 1939{'' if ok else ', one reading'}\n")
    print(len(rows), "towns placed,", sum(r[4] for r in rows), "of them read alike in two books")
    left = sorted(((v, k, sure[k]) for k, v in figure.items() if k not in used and v > 20000), reverse=True)
    print("read but not placed:", ", ".join(f"{k} {v}{'' if s else '?'}" for v, k, s in left))
    print("odd:", ", ".join(f"{r[0]} {r[3]} now {r[5]}" for r in rows if not 0.3 < r[3] / r[5] < 1.7 and r[3] > 25000))
    print("places over 60,000 now, not in the census:", ", ".join(f"{q[3]} {q[0]}" for q in places if q[0] > 60000 and q[3] not in used.values()))


main()
