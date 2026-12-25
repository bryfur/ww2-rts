#!/usr/bin/env python3
"""The lines of data/map/rivers_fought.tsv out of OpenStreetMap (ODbL), by Overpass, simplified to 150 m:  tools/map/rivers_fought.py KEEP      writes data/map/rivers_fought_lines.tsv
KEEP: a folder for the answers; what lies there is not asked for again. Says how long each river has come out, and in how many pieces: the gaps are where it runs through a lake or is called something else."""
import csv, hashlib, json, math, os, sys, time, urllib.parse, urllib.request
os.chdir(os.path.join(os.path.dirname(os.path.realpath(__file__)), '..', '..')); keep = sys.argv[1]; os.makedirs(keep, exist_ok=True)
def ask(q):
    f = f'{keep}/{hashlib.sha1(q.encode()).hexdigest()[:12]}.json'
    for t in range(8):
        if os.path.exists(f): return json.load(open(f))
        try:
            r = urllib.request.urlopen(urllib.request.Request('https://overpass-api.de/api/interpreter', urllib.parse.urlencode({'data': q}).encode(), {'User-Agent': 'map-tools/1.0'}), timeout=100).read(); j = json.loads(r)
            if 'error' in j.get('remark', ''): raise RuntimeError(j['remark'][:100])
            open(f, 'wb').write(r); time.sleep(2)
        except Exception as x: print('  ', x, flush=True); time.sleep(10 * (t + 1))
    raise SystemExit('no answer')
flat = lambda p: (p[0] * 111320 * math.cos(math.radians(p[1])), p[1] * 111320)
def thin(p, tol):
    if len(p) < 3: return p
    a, b = flat(p[0]), flat(p[-1]); dx, dy = b[0] - a[0], b[1] - a[1]; l2 = dx * dx + dy * dy + 1e-9; best, at = -1, 0
    for i in range(1, len(p) - 1): x, y = flat(p[i]); k = min(1, max(0, ((x - a[0]) * dx + (y - a[1]) * dy) / l2)); d = math.hypot(x - a[0] - k * dx, y - a[1] - k * dy); best, at = (d, i) if d > best else (best, at)
    return [p[0], p[-1]] if best <= tol else thin(p[:at + 1], tol)[:-1] + thin(p[at:], tol)
def joined(ways):                                                       # ways that go on from one another, as one line
    ways = [w for w in ways if len(w) > 1]; out = []
    while ways:
        l = ways.pop(); grew = True
        while grew:
            grew = False
            for i, w in enumerate(ways):
                if w[0] == l[-1]: l = l + w[1:]
                elif w[-1] == l[0]: l = w[:-1] + l
                elif w[0] == l[0]: l = w[::-1][:-1] + l
                elif w[-1] == l[-1]: l = l + w[::-1][1:]
                else: continue
                ways.pop(i); grew = True; break
        out.append(l)
    return out
rows = csv.DictReader([l for l in open('data/map/rivers_fought.tsv') if not l.startswith('#')], delimiter='\t', quoting=csv.QUOTE_NONE); sys.setrecursionlimit(100000)
with open('data/map/rivers_fought_lines.tsv', 'w') as o:
    o.write('# Made by tools/map/rivers_fought.py out of rivers_fought.tsv. (c) OpenStreetMap contributors, Open Database License: https://www.openstreetmap.org/copyright\nname\tgreat\tpoints\n')
    for r in rows:
        w, s, e, n = (float(r[k]) for k in ('west', 'south', 'east', 'north'))
        j = ask(f'[out:json][timeout:90];way["waterway"~"^(river|canal)$"]["name"~"^({r["osm"]})$"]({s},{w},{n},{e});out geom qt;')
        lines = [thin(l, 150) for l in joined([[(p['lon'], p['lat']) for p in x['geometry']] for x in j['elements'] if 'geometry' in x])]
        inside = lambda p: w <= p[0] <= e and s <= p[1] <= n; pieces = []
        for l in lines:                                                 # what lies in the box
            run = []
            for p in l + [None]:
                if p and inside(p): run.append(p)
                else: pieces += [run] if len(run) > 1 else []; run = []
        km = sum(math.dist(flat(a), flat(b)) for l in pieces for a, b in zip(l, l[1:])) / 1000
        print(f'{r["name"]:28s} {km:6.0f} km in {len(pieces)} pieces', flush=True)
        for l in pieces: o.write(f'{r["name"]}\t{r["great"]}\t' + ';'.join(f'{x:.4f} {y:.4f}' for x, y in l) + '\n')
