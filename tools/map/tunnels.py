#!/usr/bin/env python3
"""Today's railway tunnels out of OpenStreetMap (ODbL), by Overpass, as plain text for tunnels.cpp:  tools/map/tunnels.py KEEP OUT.txt W S E N
KEEP: a folder for the answers, one for each 10 x 6 degrees; what lies there is not asked for again. Ways that meet end to end are counted together: a passage under a road, shorter than 120 m, is no tunnel."""
import json, math, os, sys, time, urllib.parse, urllib.request
keep, out = sys.argv[1:3]; W, S, E, N = map(int, sys.argv[3:7]); os.makedirs(keep, exist_ok=True); ways = {}
for s in range(S, N, 6):
    for w in range(W, E, 10):
        f = f'{keep}/{s}_{w}.json'
        for t in range(6):
            if os.path.exists(f): break
            q = f'[out:json][timeout:120];way["railway"~"^(rail|light_rail|narrow_gauge|disused|abandoned|preserved)$"]["tunnel"]["tunnel"!="no"]({s},{w},{s + 6},{w + 10});out tags geom qt;'
            try:
                r = urllib.request.urlopen(urllib.request.Request('https://overpass-api.de/api/interpreter', urllib.parse.urlencode({'data': q}).encode(), {'User-Agent': 'map-tools/1.0'}), timeout=150).read(); j = json.loads(r)
                if 'error' in j.get('remark', ''): raise RuntimeError(j['remark'][:100])
                open(f, 'wb').write(r); print(f, len(j['elements']), flush=True); time.sleep(3)
            except Exception as x: print(f, x, flush=True); time.sleep(25 * (t + 1))
        for e in json.load(open(f))['elements']:
            if e['tags']['tunnel'] in ('yes', 'covered', 'avalanche_protector', 'cutting') and 'geometry' in e and e['tags']['tunnel'] != 'covered': ways[e['id']] = [(p['lon'], p['lat']) for p in e['geometry']]
of = {}
def root(v):
    while of.setdefault(v, v) != v: v = of[v]
    return v
size = lambda p: sum(math.hypot((a[0] - b[0]) * math.cos(math.radians(a[1])), a[1] - b[1]) * 111320 for a, b in zip(p, p[1:]))
for p in ways.values(): of[root(p[0])] = root(p[-1])
total = {}
for p in ways.values(): total[root(p[0])] = total.get(root(p[0]), 0) + size(p)
good = [p for p in ways.values() if total[root(p[0])] >= 120]
open(out, 'w').write(''.join(';'.join(f'{x:.6f} {y:.6f}' for x, y in p) + '\n' for p in good)); print(len(ways), 'ways,', len(good), 'of them in tunnels of 120 m and more,', round(sum(map(size, good)) / 1000), 'km')
