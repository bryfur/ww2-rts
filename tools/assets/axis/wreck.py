"""Burnt-out vehicles, from the living ones: NAME_wreck. Cloth, wood, glass and tyres are gone, the paint is ash, soot and rust, the turret stands askew with its gun hanging,
and what had tyres sits on its rims. A quarter of the texture of the living.
  tools/assets/blender tools/assets/axis/wreck.py Pz4 [more names]     (options as in vehicle.py; a script of its own, so that a change here bakes nothing else again)"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import importlib, math, random
import bpy
from mathutils import Matrix, Vector
import kit, paint

GONE = {'canvas', 'tilt', 'cloth', 'sack', 'leaves', 'rope', 'lamp', 'crate', 'yellow', 'red', 'black', 'seat', 'hoop'}
TURNED = {'paint': 'scorched', 'steel': 'scorched', 'chrome': 'scorched', 'white': 'faded', 'rubber': 'char', 'boards': 'char', 'wood': 'char', 'leather': 'char', 'track': 'rusty', 'rust': 'rusty', 'glass': 'gap',          # empty windows are black holes
    **{k: 'scorched' for k in ('roof', 'second', 'maroon', 'warn', 'brass', 'blue', 'milkcan')}, **{k: 'char' for k in ('plank', 'oldplank', 'log', 'ply')}, **{k: 'rusty' for k in ('galvan', 'bridge')}}

LOOK = {'faded': ((.340, .325, .305), .95, 0, .2), 'char': ((.150, .135, .125), .97, 0, .3), 'rusty': ((.370, .245, .175), .93, .2, .5), 'scorched': ((.330, .290, .260), .93, .15, .5)}


def materials(v, name):
    """The materials of a wreck, put where paint.material() finds them. Scorched plate, coloured as the fire went: soot over every opening, on the turret's roof and the engine's deck, drawn upwards;
    rust in large quiet areas lower down; pale ash round the wheels, where the rubber burned. Every wreck has a seed of its own."""
    if 'scorched' in paint._mats: return
    lin = paint.lin; seed = tuple(random.Random(name).uniform(0, 40) for _ in range(3)); src = fires(v)
    for name, look in LOOK.items():
        paint.LOOK[name] = look; m = paint.material(name)
        if name != 'scorched': continue
        t = m.node_tree; n = paint.Nodes(t); b = t.nodes['Principled BSDF']; col = b.inputs['Base Color'].links[0].from_socket; pos = t.nodes.new('ShaderNodeNewGeometry').outputs['Position']; q = n.vec('ADD', pos, seed)
        z = n.node('ShaderNodeSeparateXYZ', 2, None, {0: pos}); rough = n.mul(n.add(n.noise(q, 1.5, 4, .6), n.math('SUBTRACT', 0.0, .5)), 1.1); soot = 0.0
        for x, y, zz, r in src:                                  # a cone over each opening, wider the higher
            d = n.vec('SUBTRACT', pos, (x, y, zz)); flat = n.node('ShaderNodeVectorMath', 1, {'operation': 'LENGTH'}, {0: n.vec('MULTIPLY', d, (1, 1, 0))}); up = n.node('ShaderNodeSeparateXYZ', 2, None, {0: d})
            wide = n.mul(r, n.add(1.0, n.mul(n.math('MAXIMUM', up, 0.0), .8))); near = n.less(n.math('DIVIDE', flat, wide)); one = n.mul(n.step(n.add(near, rough), -.15, .55), n.step(n.add(up, n.mul(rough, .5)), -.55, .05)); soot = n.math('MAXIMUM', soot, one)
        rust = n.mul(n.step(n.noise(q, .55, 2), .44, .62), n.less(n.step(z, .7, 1.9))); ash = n.mul(n.less(n.step(n.add(z, n.mul(rough, .8)), .25, .95)), .55)
        col = n.mix(col, lin((.385, .300, .245)), n.mul(rust, .65)); col = n.mix(col, lin((.415, .400, .385)), ash); col = n.mix(col, lin((.120, .112, .108)), n.mul(soot, .88)); n.put(b.inputs['Base Color'], col)


def fires(v):
    """Where the fire came out: hatches, the roof of the turret, the deck over the engine (behind in tanks, in front in lorries and cars). (x, y, z, how wide)"""
    box = lambda p: ([min(q[k] for q in p.heap['main']['verts']) for k in range(3)], [max(q[k] for q in p.heap['main']['verts']) for k in range(3)]); out = [(*p.pivot, .42) for n, p in v.parts.items() if n.startswith('hatch_')][:4]
    for n, p in v.parts.items():
        if n.startswith('turret') and p.heap['main']['verts']: lo, hi = box(p); out.append(((lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, lo[2] + (hi[2] - lo[2]) * .55, min(1.1, (hi[1] - lo[1]) * .42)))
    lo, hi = box(v.parts['hull']); tank = bool(v.tracks) and not any(n == 'wheel_l_drive' and p.pivot.x < .2 * hi[0] for n, p in v.parts.items()) and any(n.startswith('turret') for n in v.parts)
    x = lo[0] + (hi[0] - lo[0]) * (.24 if tank else .82); out.append((x, 0, lo[2] + (hi[2] - lo[2]) * (.62 if tank else .45), (hi[1] - lo[1]) * .40))
    if not tank: out.append((lo[0] + (hi[0] - lo[0]) * .55, 0, lo[2] + (hi[2] - lo[2]) * .55, (hi[1] - lo[1]) * .42))
    return out


def wreck(build, seed):
    def burnt(v):
        build(v); v.props['aside'] = 1; rnd = random.Random(seed); tracked = bool(v.tracks) or any(n.startswith('track') for n in v.parts); sink = 0
        v.parts.pop('antenna', None)
        for p in v.parts.values():
            for h in p.heap.values():
                keep = [m not in GONE for m in h['mat']]
                for k in ('faces', 'smooth', 'mat'): h[k] = [x for x, y in zip(h[k], keep) if y]
                h['mat'] = [TURNED.get(m, m) for m in h['mat']]
            if not tracked and p.name.startswith('wheel') and 'radius' in p.props:           # on the rims
                r = p.props['radius']; k = .80; sink = max(sink, r * (1 - k)); p.props['radius'] = r * k
                for h in p.heap.values(): h['verts'] = [Vector((p.pivot.x + (q.x - p.pivot.x) * k, q.y, p.pivot.z + (q.z - p.pivot.z) * k)) for q in h['verts']]
        def move(names, m):
            for n in names:
                p = v.parts.get(n)
                if not p: continue
                p.pivot = m @ p.pivot
                for h in p.heap.values(): h['verts'] = [m @ q for q in h['verts']]
            v.places[:] = [(a, m @ at, (m.to_3x3() @ d), q) if q in names else (a, at, d, q) for a, at, d, q in v.places]
        lids = [n for n in v.parts if n.startswith('hatch_')]
        for n in lids:                                                                   # thrown open; some torn away
            p = v.parts[n]; at = p.pivot; q = p.props.pop('stow', [0] * 6)[3:]
            move([n], Matrix.Translation(at) @ Matrix.Rotation(math.radians(q[1] * rnd.uniform(.8, 1.5)), 4, 'Y') @ Matrix.Rotation(math.radians(q[0] * rnd.uniform(.8, 1.5)), 4, 'X') @ Matrix.Translation(-at))
        mine = {n: v.parts[n].parent for n in lids}
        for n in lids:
            if rnd.random() < .25: v.parts.pop(n)
        for t in [n for n in v.parts if n.startswith('turret')]:
            g, b = 'gun' + t[6:], 'barrel' + t[6:]; at = v.parts[t].pivot
            if g in v.parts: c = v.parts[g].pivot; move([g, b], Matrix.Translation(c) @ Matrix.Rotation(math.radians(rnd.uniform(5, 9)), 4, 'Y') @ Matrix.Translation(-c))
            yaw = rnd.choice((-1, 1)) * rnd.uniform(18, 75); arc = v.parts[t].props.get('arc'); yaw = max(arc[0], min(arc[1], yaw)) if arc else yaw                    # a gun in a hull swings only as far as it can
            lean = Matrix.Rotation(math.radians(rnd.uniform(-2.5, 2.5)), 4, 'X') @ Matrix.Rotation(math.radians(rnd.uniform(-2, 2)), 4, 'Y')
            move([t, g, b] + [n for n in lids if mine[n] == t], Matrix.Translation(at + Vector((0, 0, .015))) @ lean @ Matrix.Rotation(math.radians(yaw), 4, 'Z') @ Matrix.Translation(-at))
        if sink:
            down = Matrix.Translation((0, 0, -sink)); move(list(v.parts), down); v.copies = [(n, of, at - Vector((0, 0, sink)), t, q) for n, of, at, t, q in v.copies]
        materials(v, seed)
    return burnt


if __name__ == '__main__':
    import vehicle_names as V
    for n in V.asked():
        b, scheme, seed, *kind = V.find(n); kit.make(n.split('.')[0] + '_wreck' + n[len(n.split('.')[0]):], wreck(b, n), scheme, seed, *kind, size=256)
