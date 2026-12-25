# All .wm files into one file for the game: tools/dev/run python3 tools/assets/common/pack.py OUT [FILES...]
# WW2_WEB=1: the file for the browser, with the pages of men from near by at half size. Needs numpy and zstd, not Blender. The format is written down in src/render/pack.hpp; both must change together.
import sys, os, json, re, struct, math, resource
import numpy as np
try:
    from compression import zstd                                # Python 3.14
    def pack(b): return zstd.compress(b, options={zstd.CompressionParameter.compression_level: 9, zstd.CompressionParameter.checksum_flag: 1})
except ImportError:
    import zstandard
    def pack(b): return zstandard.ZstdCompressor(level=9, write_checksum=True).compress(b)

VERSION = 3                                                     # a section more needs no new number: readers pass over what they do not know
PAGE, MIPS = 2048, 7                                            # texture pages, and their levels: 2048 down to 32
KINDS = {k: i for i, k in enumerate(('man', 'horse', 'gun', 'vehicle', 'aircraft', 'house', 'tree', 'small', 'big', 'ship'))}
KINDS['landmark'] = KINDS['big']
KINDS['broken'] = KINDS['house']                                  # takes the colour of the house that was hit
NAMES, MODELS, LEVELS, PARTS, PLACES, SKELETONS, CLIPS, VERTICES, INDICES, POSES, PAGES, BASE, SURFACE, TASKS, DEPTHS, KICKS, CHAIN, JOINTS, SIZES, SHADES, CHUNKS, SMALL = range(1, 23)
VERTEX = np.dtype([('p', '<u2', 3), ('b', 'u1', 2), ('n', '<i2', 2), ('uv', '<u2', 2), ('c', 'u1', 4)])

def shade(p, idx, kind, height=0.8, cell=0.12):
    """Where a thing darkens the ground under it: a box, and how much of the box is really covered by what lies low."""
    t = p[idx.reshape(-1, 3)]
    low = t[(t[:, :, 2].min(1) < height)]
    if kind in ('man', 'horse', 'aircraft', 'ship', 'house', 'broken', 'tree', 'landmark') or not len(low): return (0, 0, 0, 0, 0)
    a, b = low[:, :, :2].min((0, 1)), low[:, :, :2].max((0, 1))
    n = np.clip(np.ceil((b - a) / cell).astype(int), 1, 400)
    grid = np.zeros(n + 1, bool)
    lo, hi = np.floor((low[:, :, :2].min(1) - a) / cell).astype(int), np.ceil((low[:, :, :2].max(1) - a) / cell).astype(int)
    for (x0, y0), (x1, y1) in zip(lo, hi): grid[x0:max(x1, x0 + 1), y0:max(y1, y0 + 1)] = True
    # Poles, trails and spades stick out thinly: the box shrinks to the rows and columns that are filled.
    fx, fy = grid.mean(1), grid.mean(0)
    xs, ys = np.nonzero(fx > 0.35 * fx.max())[0], np.nonzero(fy > 0.35 * fy.max())[0]
    x0, x1, y0, y1 = xs[0], xs[-1] + 1, ys[0], ys[-1] + 1
    return (a[0] + x0 * cell, a[1] + y0 * cell, a[0] + x1 * cell, a[1] + y1 * cell, float(np.clip(grid[x0:x1, y0:y1].mean() * 1.2, 0.1, 1)))

def main(out, files):
    names, where = bytearray(), {}
    def name(s):
        if s not in where: where[s] = len(names); names.extend(s.encode() + b'\0')
        return where[s]
    resource.setrlimit(resource.RLIMIT_NOFILE, (resource.getrlimit(resource.RLIMIT_NOFILE)[1],) * 2)      # every file stays open to the end; the container allows 1024 unless asked
    files = [(f, np.load(f)) for f in sorted(files)]
    heads = [json.loads(bytes(a['header']).decode()) for _, a in files]
    fail = []

    # Textures into pages: squares sorted by size fill the pages along a Z curve without gaps.
    # Pages are read one by one while the game runs, so what is met together lies together: by the lines of tools/assets/groups.
    groups = [l.split() for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'groups')) if l.strip() and l[0] != '#']
    def group(h):
        n = f"{h['family']}/{h['name']}:{h['models'][0]['kind'] if h['models'] else ''}"
        return next((i for i, g in enumerate(groups) if re.search('^' + g[1], n)), len(groups))
    squares, shared, less = [], {}, {}
    for k, h in enumerate(heads):
        for i, t in enumerate(h['textures']):
            if t['width'] != t['height'] or t['width'] not in (256, 512, 1024, 2048): fail.append(f"{h['name']}: texture of {t['width']} x {t['height']}")
            # The camera comes no nearer than 120 m, where a pixel of a large screen is 4 cm: a tank needs no more than 512 x 512, and its
            # far levels 256 x 256. What was baked finer stays in the .wm files (WW2_FINE=1 packs it as it is).
            t['drop'] = 0
            # A ship is baked at 2048 x 2048, 11 MB of the card's memory: half of that a side, and boats a quarter.
            near = 256 if '_wreck' in h['name'] else 512 if h['family'] != 'ships' or max(h['models'][0]['footprint'][3:5]) - min(h['models'][0]['footprint'][:2]) < 60 else 1024
            while not os.environ.get('WW2_FINE') and not h.get('shared') and h['family'] != 'men' and t['width'] >> t['drop'] > (near if i == 0 else 256): t['drop'] += 1
            if os.environ.get('WW2_WEB') and h.get('shared') and h['name'].startswith('men_'): t['drop'] = 1       # for the browser: pages of near men at half size, four on one
            t['width'] >>= t['drop']
            squares.append((group(h), -t['width'], k, i)); less[k, i] = t['drop']
        if h.get('shared'): shared[h['atlas']] = k
    squares.sort()
    spot, at, last, full = {}, 0, None, (PAGE // 256) ** 2
    for g, w, k, i in squares:
        n = (-w // 256) ** 2                                    # in cells of 256
        if g != last and at % full > full // 2: at = -(-at // full) * full                      # a group begins a page of its own, unless it only finds a corner used
        at = -(-at // n) * n; last = g
        page, c = divmod(at, (PAGE // 256) ** 2)
        x = sum((c >> 2 * b & 1) << b for b in range(4)); y = sum((c >> 2 * b + 1 & 1) << b for b in range(4))
        spot[k, i] = (page, x * 256, y * 256, -w); at += n
    pages = math.ceil(at / (PAGE // 256) ** 2)
    base = [[np.zeros((PAGE >> m + 2, PAGE >> m + 2, 16), np.uint8) for m in range(MIPS)] for _ in range(pages)]
    surf = [[np.zeros((PAGE >> m + 2, PAGE >> m + 2, 16), np.uint8) for m in range(MIPS)] for _ in range(pages)]
    for (k, i), (page, x, y, w) in spot.items():
        for m in range(MIPS):
            s, u, v = w >> m + 2, x >> m + 2, y >> m + 2
            base[page][m][v:v + s, u:u + s] = files[k][1][f't{i}_base_{m + less[k, i]}']; surf[page][m][v:v + s, u:u + s] = files[k][1][f't{i}_surf_{m + less[k, i]}']

    skeletons, clips, poses, known, posed = bytearray(), bytearray(), [], {}, 0
    nclips, kicks, chain, joints = 0, bytearray(), bytearray(), bytearray()
    for k, h in sorted(enumerate(heads), key=lambda q: not q[1]['name'].startswith('near_')):       # the movements of men come from the file made last: near.py's
        for i, s in enumerate(h['skeletons']):
            if s['name'] in known:
                if heads[known[s['name']][1]]['skeletons'][known[s['name']][2]]['bones'] != s['bones']: fail.append(f"{h['name']}: skeleton {s['name']} has other bones than in {heads[known[s['name']][1]]['name']}")
                continue
            known[s['name']] = (len(known), k, i)
            m = files[k][1][f's{i}'].astype(np.float32)
            skeletons += struct.pack('<5I', name(s['name']), len(s['bones']), nclips, len(s['clips']), posed)
            if m.shape[0] > 8192: fail.append(f"{h['name']}: {m.shape[0]} steps of movement for skeleton {s['name']}; 8192 at most, or the game shows the wrong ones (Models::step)")
            for c in s['clips']: kicks += struct.pack('<f', c.get('kick', -1)); chain += struct.pack('<2I', name(c.get('from', '')), name(c.get('to', ''))); clips += struct.pack('<4I2f', name(c['name']), c['first'], c['count'], c['loop'], c['metres'], c['seconds'])
            for j in s.get('joints') or [[0, 0, 0, 0]] * len(s['bones']): joints += struct.pack('<3fI', *j)
            nclips += len(s['clips']); posed += m.shape[0] * m.shape[1]; poses.append(m.reshape(-1, 12))

    models, levels, parts, places = [], bytearray(), bytearray(), bytearray()
    nl = np_ = npl = nv = ni = 0
    tasks, depths, shades, sizes = bytearray(), bytearray(), bytearray(), bytearray()
    seen = {}
    near = {m['name'] for h in heads if h['name'].startswith('near_') for m in h['models']}        # men made by men/near.py take the place of the older ones of the same name
    for h in heads: h['drop'] = {m['name'] for m in h['models']} & near if not h['name'].startswith('near_') else set()
    for k, h in enumerate(heads):                           # a level that is no coarser than the one before is not needed
        for j, m in enumerate(h['models']):
            n = [len(files[k][1][f'm{j}_i{i}']) for i in range(len(m['levels']))]
            while len(n) > 1 and n[-1] > n[-2]: n.pop(); m['levels'].pop()
    # Shapes in pieces, for a reader at the end of a line: first the far levels of everything, then the near ones of what is met together.
    pieces, piece, twice = [[[], [], 0, 0]], {}, set()
    MOST = (100000, 200000)                                 # vertices and indices in a piece, 2.4 MB: the graphics card has places of one size and changes what is in them
    def together(h, n):                                     # within a group: what one country or one kind of land has; men by their army
        w = n.split('_')
        return (w[1] if len(w) > 2 else '') if h['family'] == 'build' else re.match('[A-Z]+[a-z]*', n)[0] if h['family'] == 'men' else ''
    order = sorted((group(h), together(h, m['name']), k, j) for k, h in enumerate(heads) for j, m in enumerate(h['models']) if m['name'] not in h['drop'])
    for _, _, k, j in order:
        m = heads[k]['models'][j]
        n = [(len(files[k][1][f'm{j}_v{i}']), len(files[k][1][f'm{j}_i{i}'])) for i in range(len(m['levels']))]
        for i in range(1, len(n)):                          # the same shape again (whoever has no finest level of his own): stored once
            if n[i] == n[i - 1] and all(np.array_equal(files[k][1][f'm{j}_{c}{i}'], files[k][1][f'm{j}_{c}{i - 1}']) for c in 'vi'): twice.add((k, j, i))
        n = [(0, 0) if (k, j, i) in twice else q for i, q in enumerate(n)]
        near = [i for i in range(len(n)) if i < max(2, len(n) - 2) and i < len(n) - 1]
        if near and (len(pieces) == 1 or any(pieces[-1][2 + q] + sum(n[i][q] for i in near) > MOST[q] for q in (0, 1))): pieces.append([[], [], 0, 0])
        for i in range(len(n)): w = piece[k, j, i] = len(pieces) - 1 if i in near else 0; pieces[w][2] += n[i][0]; pieces[w][3] += n[i][1]
    chunks, start = bytearray(), []
    for q in pieces: q[3] += q[3] & 1; start.append([nv, ni]); chunks += struct.pack('<4I', nv, q[2], ni, q[3]); nv += q[2]; ni += q[3]
    for k, h in enumerate(heads):
        a = files[k][1]
        for j, m in enumerate(h['models']):
            if m['name'] in h['drop']: continue
            if m['name'] in seen: fail.append(f"{m['name']} is made twice: {seen[m['name']]} and {files[k][0]}"); continue
            seen[m['name']] = files[k][0]
            depths += struct.pack('<f', m.get('depth', 0)); sizes += struct.pack('<f', m.get('size', 1))
            lo, hi = np.array(m['lo']), np.array(m['hi'])
            shades += struct.pack('<5f', *shade(lo + a[f'm{j}_v0']['p'] / 65535.0 * np.maximum(hi - lo, 1e-3), a[f'm{j}_i0'], m['kind']))
            rec = (name(m['name']), KINDS[m['kind']], len(m['levels']), known[m['skeleton']][0] if m['skeleton'] else 0xffff, nl, np_, len(m['parts']), npl, len(m['places']), *lo, *np.maximum(hi - lo, 1e-3), *m['footprint'], int(m.get('weight', 10)))
            models.append((m['name'], struct.pack('<IBBH5I3f3f6fI', *rec)))
            for i, l in enumerate(m['levels']):
                if (k, j, i) in twice: levels += levels[-40:]; nl += 1; continue
                v, idx = a[f'm{j}_v{i}'], a[f'm{j}_i{i}']
                uv = v['uv'].astype(np.float64)
                if h['atlas']:
                    if h['atlas'] not in shared: fail.append(f"{m['name']}: no atlas {h['atlas']}"); continue
                    q, count = shared[h['atlas']], len(heads[shared[h['atlas']]]['textures'])
                    half = min(count - 1, max(0, int(uv[:, 1].mean() * count)))
                    uv[:, 1] = uv[:, 1] * count - half
                    if uv[:, 1].min() < -0.01 or uv[:, 1].max() > 1.01: fail.append(f"{m['name']}_{i}: uses both halves of atlas {h['atlas']}")
                    page, x, y, w = spot[q, half]
                else: page, x, y, w = spot[k, l['texture']]
                uv = np.stack([(x + uv[:, 0] * w) / PAGE, (y + (1 - uv[:, 1]) * w) / PAGE], 1)
                o, s = uv.min(0), np.maximum(np.ptp(uv, 0), 1e-6)
                if h['name'].startswith('near_'): o, s = np.array([x, y]) / PAGE, np.array([w, w]) / PAGE         # the whole page: so parts that several share are the same to the last bit
                q = np.zeros(len(v), VERTEX)
                for f in ('p', 'b', 'n', 'c'): q[f] = v[f]
                q['uv'] = np.round((uv - o) / s * 65535)
                w = piece[k, j, i]; to = start[w]
                levels += struct.pack('<3Ii2I4f', to[1], len(idx), l['solid'], to[0], len(v), page, *o, *s)
                pieces[w][0].append(q); pieces[w][1].append(idx.astype('<u2')); nl += 1; to[0] += len(v); to[1] += len(idx)
            for p in m['parts']:
                rx, ry, rz = [math.radians(v) / 2 for v in p['stow'][3:]]
                cx, sx, cy, sy, cz, sz = math.cos(rx), math.sin(rx), math.cos(ry), math.sin(ry), math.cos(rz), math.sin(rz)      # turn about x, then y, then z
                turn = (sx * cy * cz - cx * sy * sz, cx * sy * cz + sx * cy * sz, cx * cy * sz - sx * sy * cz, cx * cy * cz + sx * sy * sz)
                parts += struct.pack('<3fI3fi3ff4f3f2fI2f', *p['pivot'], p['kind'], *p['axis'], p['parent'], *p['ahead'], p['size'], *turn, *p['stow'][:3], *[math.radians(v) for v in p['arc']], name(p['name']), 0, 0)
                np_ += 1
            for p in m['places']:
                bone = -1
                if m['skeleton']:
                    _, q, i = known[m['skeleton']]; b = heads[q]['skeletons'][i]['bones']
                    bone = b.index(p['bone']) if p['bone'] in b else 0
                tasks += struct.pack('<I', name(p.get('clip', '')))
                places += struct.pack('<Ii3f3f', name(p['name']), bone if m['skeleton'] else p['part'], *p['at'], *p['ahead']); npl += 1
    if fail:
        for f in fail: print('BAD: ' + f)
        sys.exit(1)

    sections = [(NAMES, 0, bytes(names)), (MODELS, 0, b''.join(b for _, b in models)), (LEVELS, 0, bytes(levels)), (PARTS, 0, bytes(parts)), (PLACES, 0, bytes(places)), (SKELETONS, 0, bytes(skeletons)),
                (CLIPS, 0, bytes(clips)), (POSES, 0, b''.join(p.tobytes() for p in poses)),
                (PAGES, 0, struct.pack('<3I', pages, PAGE, MIPS)), (TASKS, 0, bytes(tasks)), (DEPTHS, 0, bytes(depths)), (KICKS, 0, bytes(kicks)), (CHAIN, 0, bytes(chain)), (JOINTS, 0, bytes(joints)), (SIZES, 0, bytes(sizes)), (SHADES, 0, bytes(shades))]
    sections.append((CHUNKS, 0, bytes(chunks)))
    for i, q in enumerate(pieces): sections += [(VERTICES, i, b''.join(v.tobytes() for v in q[0])), (INDICES, i, b''.join(v.tobytes() for v in q[1]).ljust(q[3] * 2, b'\0'))]
    # Every page as a picture of 128 x 128 and below, colour and surface: they always stay on the card, for what waits for its page.
    sections.append((SMALL, 0, b''.join(m.tobytes() for p in range(pages) for t in (base, surf) for m in t[p][4:])))
    for p in range(pages): sections += [(BASE, p, b''.join(m.tobytes() for m in base[p])), (SURFACE, p, b''.join(m.tobytes() for m in surf[p]))]
    body = [pack(s) if s else b'' for _, _, s in sections]
    where = 32 + 32 * len(sections)
    table = b''
    for (kind, index, s), b in zip(sections, body): table += struct.pack('<2I3Q', kind, index, where, len(b), len(s)); where += len(b)
    with open(out + '.new', 'wb') as f: f.write(struct.pack('<8s2IQQ', b'WW2MODEL', VERSION, len(sections), where, 0) + table + b''.join(body))
    os.replace(out + '.new', out)
    print('%s: %.1f MB, %d models, %d vertices, %d triangles, %d movements, %d texture pages (%d%% full, %.0f MB on the graphics card)' %
          (out, where / 1e6, len(models), nv, ni // 3, nclips, pages, 100 * at / max(1, pages * 64), pages * 2 * sum((PAGE >> m) ** 2 for m in range(MIPS)) / 1e6))

if __name__ == '__main__':
    a = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    root = os.path.join(os.getcwd(), 'out', 'assets')
    main(a[0], a[1:] or [os.path.join(d, f) for d, _, fs in os.walk(root) for f in fs if f.endswith('.wm') and not d.endswith('/common')])
