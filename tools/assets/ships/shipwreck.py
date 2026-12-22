"""Broken ships, made from the living ones by rule, so that every hull of the list can have them: shipwreck.py SCRIPT NAME STATE [--look]     (SCRIPT without .py)

sunk     upright on the bottom of shallow water: burnt out, the main deck at the surface, down by one end, masts broken, guns askew      NAME_sunk
side     capsized: lying on the bottom on her side, half of the red hull above water                                                     NAME_side
broken   the bow torn off by a mine or torpedo: the after part burning, down by the head, the bow afloat upside down beside it           NAME_broken
z = 0 stays the surface of the water; how deep it must be there stands in data/units/ship_wrecks.tsv (looks.py writes it). Place `smoke` where she burns, `oil` where the oil comes up.
Boats, canvas and rigging are gone, the paint is blistered, rusted and sooted. All one part: nothing moves. Nobody lies about."""
import sys, os, importlib; H = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, H)
from yard import *
import mats

LOST = {'canvas', 'white', 'wood'}


def burnt(name, rgb, soot=.55, rust=.8):
    """plate after a fire: the old paint in shreds, rust, soot that rises from below, ash on what lies flat"""
    s = mats.Surface(name); c = s.shade(rgb, .62 + .30 * s.noise(.25, 4, 3.0)); side = 1.0 - s.up.abs().step(.5, .85)
    r = (s.noise(.5, 5, 5.5, (1, 1, .25)).step(.52, .70) * rust).clamp(); c = s.mix(r, c, (.33, .205, .14)); c = s.mix((s.noise(1.7, 4, 9.1).step(.58, .74) * .4 * rust).clamp(), c, (.22, .135, .10))
    k = (s.noise(.045, 5, 1.7).step(.38, .66) * soot + s.noise(.8, 4, 6.0, (1, 1, .15)).step(.50, .70) * side * soot * .8).clamp(); c = s.mix(k, c, (.055, .05, .048))
    ash = (s.up.step(.75, 1.0) * s.noise(.6, 4, 2.2).step(.45, .65) * .5).clamp(); c = s.mix(ash, c, (.42, .40, .37)); corner = 1.0 - s.ao(1.2).step(.2, .95)
    return s.done(s.mix((corner * .5).clamp(), c, (.04, .038, .036)), .93, 0.0, 1.0 - s.noise(.5, 5, 5.5).step(.52, .70) * .4)


def fouled(name, rgb=(.30, .15, .115)):
    """the bottom of a ship that has come up into the air: old red paint, weed, rust"""
    s = mats.Surface(name); c = s.shade(rgb, .70 + .5 * s.noise(.4, 4, 2.0)); c = s.mix(s.noise(.7, 5, 4.0).step(.48, .62) * .7, c, (.145, .18, .10)); return s.done(s.mix(s.noise(.3, 4, 8.0).step(.58, .70) * .6, c, (.36, .23, .15)), .95)


def coloured(M, state):
    s = M.ship; hull, upper = s.colours['hull'], s.colours['upper']; k = .75 if state == 'side' else 1.0
    M.materials = {'paint': burnt('paint', upper, .75 * k), 'hull': burnt('hull', hull, .5 * k), 'plate': burnt('plate', (.30, .31, .32), .7 * k), 'deck': burnt('deck', (.30, .25, .20), .9 * k, .25), 'bottom': fouled('bottom') if state != 'sunk' else sea.bottom(), 'dark': mats.plain('dark', (.04, .038, .036), .95, dust=0),
                   'rust': burnt('rust', (.30, .20, .15), .5), 'black': mats.plain('black', (.075, .07, .068), .92, vary=.5, dust=0), 'steel': burnt('steel', (.30, .29, .28), .6)}


def fold(M):
    """everything into the one part `hull`, guns and turrets turned as they stopped"""
    rnd = random.Random(M.name); m = M.parts['hull']; under = lambda n: [n] + [q for k, p in M.parent.items() if p == n for q in under(k)]
    rot = lambda c, deg, ax: Matrix.Translation(c) @ Matrix.Rotation(math.radians(deg), 4, ax) @ Matrix.Translation(-c)
    for n in [k for k in M.parts if k.startswith('turret')]:
        t = rot(M.parts[n].origin.copy(), rnd.choice((-1, 1)) * rnd.uniform(4, 42), 'Z') @ rot(M.parts[n].origin.copy(), rnd.uniform(-3, 3), 'X')
        g = [k for k in under(n) if k.startswith('gun')]
        for k in g:
            u = rot(M.parts[k].origin.copy(), rnd.uniform(-6, 9), 'Y')
            for q in under(k): M.parts[q].v = [u @ p for p in M.parts[q].v]
        for q in under(n): M.parts[q].v = [t @ p for p in M.parts[q].v]
    for n, p in M.parts.items():
        if n == 'hull': continue
        b = len(m.v); f0 = len(m.f); m.v += p.v
        for i, f in enumerate(p.f):
            m.f.append([b + j for j in f]); m.mat.append(p.mat[i]); m.smooth.append(p.smooth[i]); m.plate.append(p.plate[i]); m.size.append(p.size[i]); m.deep.append(min(p.deep[i], 2))
    M.parts = {'hull': m}; M.parent = {'hull': None}; M.props = {'hull': {}}; M.most = {}; M.places = []


def keep(m, new):
    """the faces of a mesh again: new = [(vertex numbers, number of the old face)]"""
    sets = {a: getattr(m, a) for a in ('far', 'mid', 'only_far', 'must') if hasattr(m, a)}; cols = {a: getattr(m, a) for a in ('mat', 'smooth', 'plate', 'size', 'deep')}
    m.f = [f for f, _ in new]
    for a, c in cols.items(): setattr(m, a, [c[i] for _, i in new])
    m.plate = [p if len(p) == len(f) else [(9, 9)] * len(f) for p, f in zip(m.plate, m.f)]; m.size = [z if len(p) == 4 and p[0] != (9, 9) else (99, 99, 0) for z, p in zip(m.size, m.plate)]
    for a, c in sets.items(): setattr(m, a, {k for k, (_, i) in enumerate(new) if i in c})


def stripped(M):
    """what burns or blows away is gone; masts snap"""
    m = M.parts['hull']; s = M.ship; new = []
    for i, f in enumerate(m.f):
        if m.mat[i] in LOST or (m.deep[i] == 0 and m.mat[i] == 'black' and max((m.v[a] - m.v[f[0]]).length for a in f) > 7) or m.deep[i] == -1: continue
        new.append((f, i))
    keep(m, new); rnd = random.Random(M.name + 'mast'); done = set(); m.mat = [{'glass': 'dark', 'brass': 'steel', 'boot': 'black', 'flight': 'plate', 'stack': 'paint', 'band': 'paint'}.get(q, q) for q in m.mat]
    houses = [b for _, b in s.rough]
    gone, bent = set(), {}
    for x, z0, z1, r in sorted(s.poles, key=lambda p: p[1] - p[2])[:4]:
        roof = max([b[4] for b in houses if b[0] < x < b[1] and b[1] - b[0] > 4.2 and b[2] > 1.7 and b[4] < z1 - 4] + [z0])
        if z1 - roof < 4 or any(abs(x - q) < 3 for q in done): continue
        done.add(x); way = rnd.uniform(0, 6.28); t = Matrix.Translation((x, 0, roof)) @ Matrix.Rotation(way, 4, 'Z') @ Matrix.Rotation(math.radians(rnd.uniform(18, 60)), 4, 'X') @ Matrix.Rotation(-way, 4, 'Z') @ Matrix.Diagonal((1, 1, rnd.uniform(.45, .8), 1)) @ Matrix.Translation((-x, 0, -roof))
        near = {j for j, p in enumerate(m.v) if p.z > roof + 1.6 and abs(p.x - x) < 4.6 and abs(p.y) < 5.5 and not any(abs(p.x - q[0] + q[5] * (p.z - q[3])) < q[1] + .5 for q in s.stacks)}
        for i, f in enumerate(m.f):                                          # yards and tops fall away, the pole itself leans over
            if i in getattr(m, 'only_far', ()): continue
            if any(j in near for j in f) and max(m.v[j].z for j in f) - min(m.v[j].z for j in f) > (z1 - z0) * .3 and all(abs(m.v[j].y) < 5 for j in f): bent.update({j: t for j in f if j in near})
            elif all(j in near for j in f): gone.add(i)
    for j, t in bent.items(): m.v[j] = t @ m.v[j]
    keep(m, [(f, i) for i, f in enumerate(m.f) if i not in gone])


def turned(M, t):
    m = M.parts['hull']; m.v = [t @ p for p in m.v]


def cut(M, c, rag):
    """the mesh parted at x = c along a ragged edge: two lists of faces (behind, before) with new vertices in the one list"""
    m = M.parts['hull']; jag = lambda p: rag * (math.sin(p.y * 2.3 + p.z * 1.1) * .6 + math.sin(p.z * 3.7 - p.y * 1.3 + 1.0) * .5); d = [p.x - c - jag(p) for p in m.v]; made = {}

    def between(a, b, side):
        k = (min(a, b), max(a, b), side)
        if k not in made: u = d[a] / (d[a] - d[b]); m.v.append(m.v[a] + (m.v[b] - m.v[a]) * u); made[k] = len(m.v) - 1
        return made[k]
    parts = ([], [])
    for i, f in enumerate(m.f):
        for side, sg in enumerate((-1, 1)):
            out = []
            for a, b in zip(f, f[1:] + f[:1]):
                if d[a] * sg >= 0: out.append(a)
                if d[a] * d[b] < 0: out.append(between(a, b, side))
            if len(out) > 2: parts[side].append((out, i))
    return parts


def section(s, x, n=1.0):
    """half the outline of the hull across at x, from the keel up"""
    z1 = s.top(x); return [(s.width(x, z, z1) * n if z > -s.T * .99 else .05, z) for z in (-s.T, -s.T * .97, -s.T * .8, -s.T * .45, 0, z1 * .5, z1)]


def wall(M, x, face, deep):
    """the inside seen at the break: a bulkhead and the edges of the decks. face +1: seen from before"""
    m, s = M.parts['hull'], M.ship; p = section(s, x, .97); q = [(x, y, z) for y, z in p] + [(x, -y, z) for y, z in p[::-1]]; m.depth = 2
    with m.of('dark'): m.poly(q, flip=face < 0)
    with m.of('rust'), m.core(1):
        z = -s.T * .55; top = p[-1][1]
        while z < top - 1.4:
            w = s.width(x, z, top) * .94; e = x + face * deep * random.Random(z).uniform(.4, 1.1)
            q = [(x, -w), (e, -w * .9), (e, w * .85), (x, w)][::face]; m.hexa([(a, b, z) for a, b in q], [(a, b, z + .16) for a, b in q])
            z += 2.6


def light(m, attr, limit):
    """drop the least of the far plates (they stand in order of importance) until so many triangles are left"""
    k = getattr(m, attr, set()); first = getattr(m, 'must', set()); n = lambda: sum(len(m.f[i]) - 2 for i in k)
    for i in sorted(k - first, reverse=True):
        if n() <= limit: break
        k.discard(i)


def hollow(M, x0=-1e9):
    """for a ship on her side the far levels need her bottom too"""
    m, s = M.parts['hull'], M.ship; h = s.h
    for level, ks in ((2, (0, .08, .25, .5, .75, .92, 1.0)), (3, (0, .17, .5, .82, 1.0))):
        P = [(-s.L / 2 + s.L * k, k) for k in ks]; P = P if x0 < -1e8 else [(x0, (x0 + s.L / 2) / s.L)] + [q for q in P if q[0] > x0 + s.L * .03]; R = [[(h.end(x, z, k), y if k not in (0, 1) else .05, z) for y, z in ((.05, -s.T), (at(h.water, x) * .82, -s.T * .84), (at(h.water, x) if k not in (0, 1) else .05, -.4))] for x, k in P]
        n0 = len(m.f)
        with m.last(level), m.of('bottom'):
            for a, b in zip(R, R[1:]):
                for i in range(2): m.quad(b[i], a[i], a[i + 1], b[i + 1]); f = lambda p: (p[0], -p[1], p[2]); m.quad(f(a[i]), f(b[i]), f(b[i + 1]), f(a[i + 1]))
        m.must = getattr(m, 'must', set()) | set(range(n0, len(m.f)))


def wreck(M, state):
    s = M.ship; name = M.name; L, B, T = s.L, s.B, s.T; coloured(M, state); fold(M); stripped(M); m = M.parts['hull']; R = lambda deg, ax: Matrix.Rotation(math.radians(deg), 4, ax); deck = s.top(0)
    funnel_x = s.stacks[0][0] if s.stacks else 0
    if state == 'sunk':
        rnd = random.Random(name); trim = min(1.6, 60 / L) * rnd.choice((1, -1)); heel = rnd.uniform(3, 7) * rnd.choice((1, -1)); down = max(.6, deck - (.9 if L > 60 else .5)); t = Matrix.Translation((0, 0, -down)) @ R(heel, 'X') @ R(trim, 'Y'); turned(M, t); need = T + down
        smoke, oil = t @ V((funnel_x + L * .08, 0, deck + 3)), V((-L * .1, B * .6 * (1 if heel < 0 else -1), 0))
    elif state == 'side':
        hollow(M); sg = random.Random(name).choice((1, -1)); t = Matrix.Translation((0, 0, -B * .12)) @ R(2.0 if L < 120 else 1.0, 'Y') @ R(98 * sg, 'X') @ Matrix.Translation((0, 0, T * .25)); turned(M, t); need = B * .5 + B * .12
        smoke, oil = V((L * .1, 0, B * .30)), V((0, -sg * (deck + 3), 0))
    else:
        c = L * (.26 if L > 60 else .22); hollow(M, c + L * .012); old = len(m.v); aft, bow = cut(M, c, min(1.3, L * .012)); n = len(aft); keep(m, aft + bow); behind = {j for f in m.f[:n] for j in f}; before = {j for f in m.f[n:] for j in f}
        for j in behind & before: raise SystemExit('the two parts hang together')
        inner = {'hull': 'rust', 'paint': 'rust', 'bottom': 'rust', 'black': 'rust', 'plate': 'dark', 'deck': 'dark'}
        for i in range(len(m.f)):                                              # the plating seen from within beside the break
            if m.mat[i] in inner and any(j >= old for j in m.f[i]) and i not in getattr(m, 'only_far', ()):
                p = [m.v[j] for j in m.f[i]]; nrm = (p[1] - p[0]).cross(p[2] - p[0]); nrm = nrm.normalized() * .08 if nrm.length > 1e-6 else V((0, 0, 0)); b = len(m.v); m.v += [q - nrm for q in p]
                (behind if m.f[i][0] in behind else before).update(range(b, b + len(p))); m.f.append(list(range(b, b + len(p)))[::-1]); m.mat.append(inner[m.mat[i]]); m.smooth.append(False); m.plate.append([(9, 9)] * len(m.f[i])); m.size.append((99, 99, 0)); m.deep.append(1)
        n = len(m.f) - len(bow); wall(M, c - min(2.2, L * .02), 1, min(2.2, L * .02) * 1.2); k = len(m.f); v1 = {j for f in m.f[n + len(bow):k] for j in f}; wall(M, c + min(1.6, L * .015), -1, min(1.6, L * .015)); v2 = {j for f in m.f[k:] for j in f}
        n1 = len(m.f)
        for lev in (2, 3):
            for x, f in ((c, 1), (c, -1)):
                with m.last(lev), m.of('dark'): p = [(s.width(x, -.4), -.4), (s.width(x, s.top(x)), s.top(x))]; m.poly([(x, p[0][0], p[0][1]), (x, p[1][0], p[1][1]), (x, -p[1][0], p[1][1]), (x, -p[0][0], p[0][1])], flip=f < 0)
        faces = m.f[n1:]; v1 |= {j for f in faces[::2] for j in f}; v2 |= {j for f in faces[1::2] for j in f}; m.must = getattr(m, 'must', set()) | set(range(n1, len(m.f)))
        ta = Matrix.Translation((0, 0, -deck * .16)) @ R(min(2.6, 150 / L), 'Y') @ R(4, 'X'); tb = Matrix.Translation((c + L * .10, B * 1.1, -T * .25)) @ R(38, 'Z') @ R(-9, 'Y') @ R(112, 'X') @ Matrix.Translation((-c, 0, 0))
        for j, p in enumerate(m.v): m.v[j] = (tb if j in before or j in v2 else ta) @ p
        need = T + L * .02; smoke, oil = ta @ V((c - L * .05, 0, deck + 1)), V((c + 2, 0, 0))
    for a, l in (('mid', 780), ('far', 146)): light(m, a, l)
    M.name = f'{name}_{state}'; M.place('smoke', smoke); M.place('oil', oil); M.kind = 'ship'; M.flags = {'aside': 1}; M.FAR = {1: {'hull': 3400 if s.big else 1700}, 2: {'hull': 780}, 3: {'hull': 146}}; M.need = need; return M


def make(script='poland', name='Gryf', state='sunk'): return wreck(importlib.import_module(script).make(name), state)


def table(out):
    """data/units/ship_wrecks.tsv: which broken ships the list holds, and how deep the water must be there"""
    rows = []
    for l in open(os.path.join(H, 'list')):
        w = l.split()
        if w and w[0] == 'shipwreck.py': M = make(*w[1:]); rows.append(f'{w[2]}\t{w[3]}\t{M.name}\t{M.need:.1f}\t{M.ship.L:g}')
    with open(out, 'w') as f:
        f.write('model\tstate\twreck\tdepth\tlength\n# Broken ships (tools/assets/ships/shipwreck.py, which writes this table: shipwreck.py --table). model: the living ship, as in ship_looks.tsv. state: sunk upright, on her side, bow broken off.\n'
                '# wreck: name of the model; its z = 0 is the surface of the water, x the way she pointed. depth: metres of water she needs there to lie on the bottom, or to float (broken). A state of a ship that is not here: add a line to tools/assets/ships/list.\n' + '\n'.join(rows) + '\n')


if __name__ == '__main__':
    if '--table' in sys.argv: table('data/units/ship_wrecks.tsv'); sys.exit()
    bpy.ops.wm.read_factory_settings(use_empty=True); a = [q for q in sheet.args() if q and q[0] != '-']; M = make(*a); done(M, M.ship.L * 1.15, 1024)
