#!/usr/bin/env python3
"""Divisions as they are built: read data/oob/structure.tsv, take a division type apart and add it up.

    python3 tools/oob/structure.py "German panzer division, 1st"      # its tree, with men and weapons
    python3 tools/oob/structure.py --list                             # all types that have a structure

check.py uses the same functions. A design screen needs no more than this: the tree is the division, and totals() is what it costs and holds.
"""
import collections, os, sys

DATA = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + "/data/oob/"
HORSES_PER_VEHICLE = 8              # in a motorised division, for the horses a company would have elsewhere
GUNS, TANKS = ("field_gun", "heavy_howitzer", "siege_gun"), ("light_tank", "medium_tank", "support_tank", "heavy_tank")


def rows(name):
    lines = [l.rstrip("\n").split("\t") for l in open(DATA + name + ".tsv", encoding="utf-8") if l[0] != "#"]
    return [dict(zip(lines[0], c)) for c in lines[1:]]


class Structure:
    def __init__(self):
        self.types = {r["type"]: r for r in rows("division_types") + rows("division_types_1936")}
        self.companies = {r["company_type"]: r for r in rows("company_types")}
        self.support = {r["id"]: r for r in rows("support_units")}
        self.formations = {r["id"]: r for r in rows("formations")}
        self.equipment = {r["id"]: r for r in rows("equipment")}
        self.parts = collections.OrderedDict()
        for r in rows("structure"):
            self.parts.setdefault(r["owner"], []).append((int(r["count"]), r["part_kind"], r["part"], r["role"]))

    def leaves(self, owner, count=1, role="", seen=()):
        """The companies and support units of a type or formation: (count, "company" or "support", name, role)."""
        if owner in seen:
            raise ValueError("%s contains itself" % owner)
        for n, kind, part, r in self.parts[owner]:
            if kind == "formation":
                yield from self.leaves(part, count * n, r or role, seen + (owner,))
            else:
                yield count * n, kind, part, r or role

    def one(self, kind, part, motorised):
        """Men, horses, vehicles, motorcycles and equipment of one company or support unit."""
        if kind == "company":
            r = self.companies[part]
            men, horses, vehicles = int(r["establishment"]), int(r["horses"]), int(r["vehicles_all"])
        else:
            r = self.support[part]
            men, horses, vehicles = int(r["men"]), int(r["horses"]), int(r["vehicles"])
        if motorised:
            horses, vehicles = 0, vehicles + (horses + HORSES_PER_VEHICLE - 1) // HORSES_PER_VEHICLE
        return men, horses, vehicles, int(r["motorcycles"]), [(e.split(":")[0], int(e.split(":")[1])) for e in r["equipment"].split()]

    def totals(self, owner, motorised=None):
        if motorised is None:
            motorised = owner in self.types and (self.types[owner]["motorised"] == "1" or self.types[owner]["armoured"] == "1")
        t = collections.Counter()
        t["equipment"] = collections.Counter()
        for n, kind, part, role in self.leaves(owner):
            men, horses, vehicles, cycles, equipment = self.one(kind, part, motorised)
            if role == "field replacement battalion":
                t["replacements"] += n * men                    # counted apart: it did not march with the division
                continue
            t["men"] += n * men
            t["horses"] += n * horses
            t["vehicles"] += n * vehicles
            t["motorcycles"] += n * cycles
            for e, c in equipment:
                t["equipment"][e] += n * c
        for e, c in t["equipment"].items():
            k = self.equipment[e]["kind"]
            t["guns"] += c if k in GUNS else 0
            t["tanks"] += c if k in TANKS else 0
            t["at_guns"] += c if k == "at_gun" else 0
            t["cars"] += c if k == "carrier" else 0
        return t

    def name(self, kind, part):
        return part if kind == "company" else (self.formations if kind == "formation" else self.support)[part]["name"]

    def tree(self, owner, depth=0, motorised=False):
        for n, kind, part, _ in self.parts[owner]:
            men = self.totals(part, motorised)["men"] if kind == "formation" else self.one(kind, part, motorised)[0]
            print("%s%s%s  (%d men%s)" % ("    " * depth, "%d x " % n if n > 1 else "", self.name(kind, part), men, " each" if n > 1 else ""))
            if kind == "formation":
                self.tree(part, depth + 1, motorised)


if __name__ == "__main__":
    s = Structure()
    if len(sys.argv) != 2 or sys.argv[1] in ("-h", "--help"):
        sys.exit(__doc__)
    if sys.argv[1] == "--list":
        print("\n".join(t for t in s.parts if t in s.types))
        sys.exit()
    if sys.argv[1] not in s.parts:
        sys.exit("no structure for %r; --list shows those that have one" % sys.argv[1])
    t, w = s.totals(sys.argv[1]), s.types.get(sys.argv[1])
    s.tree(sys.argv[1])
    print("\nmen %d%s, horses %d, vehicles %d, motorcycles %d" % (t["men"], " (published %s)" % w["men"] if w else "", t["horses"], t["vehicles"], t["motorcycles"]))
    print(", ".join("%s %d" % (s.equipment[e]["name"], n) for e, n in t["equipment"].most_common()))
