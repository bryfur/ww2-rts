"""Burnt-out vehicles, from the living ones: NAME_wreck. Cloth, wood, glass and tyres are gone, the paint is ash, soot and rust, the turret stands askew with its gun hanging,
and what had tyres sits on its rims. Half the texture of the living.
  tools/assets/blender tools/assets/axis/wreck.py Pz4 [more names]     (options as in vehicle.py; a script of its own, so that a change here bakes nothing else again)"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import importlib, math, random
import bpy
from mathutils import Matrix, Vector
import kit, paint

GONE = {'glass', 'canvas', 'tilt', 'cloth', 'sack', 'leaves', 'rope', 'lamp', 'leather', 'crate', 'yellow', 'red', 'black'}
TURNED = {'paint': 'scorched', 'steel': 'scorched', 'chrome': 'scorched', 'white': 'ash', 'rubber': 'char', 'boards': 'char', 'wood': 'char', 'track': 'rusty', 'rust': 'rusty'}

LOOK = {'char': ((.150, .135, .125), .97, 0, .3), 'rusty': ((.370, .245, .175), .93, .2, .5), 'scorched': ((.330, .290, .260), .93, .15, .5)}


def materials():
    """The three materials of a wreck, put where paint.material() finds them. Scorched plate: ash on what faces up, rust in patches, soot where the fire licked out."""
    if 'scorched' in paint._mats: return
    lin = paint.lin
    for name, look in LOOK.items():
        paint.LOOK[name] = look; m = paint.material(name)
        if name != 'scorched': continue
        t = m.node_tree; n = paint.Nodes(t); b = t.nodes['Principled BSDF']; col = b.inputs['Base Color'].links[0].from_socket; pos = t.nodes.new('ShaderNodeNewGeometry').outputs['Position']
        ash = n.step(n.add(n.mul(n.noise(pos, 1.6, 3), .6), n.mul(n.noise(pos, 6, 4), .5)), .50, .66); soot = n.step(n.add(n.noise(pos, 1.1, 3), n.mul(n.noise(pos, 38, 4), .15)), .60, .70)
        col = n.mix(col, lin((.470, .450, .430)), n.mul(ash, .8)); col = n.mix(col, lin((.115, .105, .100)), n.mul(soot, .85)); col = n.mix(col, lin((.430, .270, .180)), n.mul(n.step(n.noise(pos, 3.1, 4), .56, .66), .7))
        n.put(b.inputs['Base Color'], col)


def wreck(build, seed):
    def burnt(v):
        materials()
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
    return burnt


if __name__ == '__main__':
    import vehicle_names as V
    for n in V.asked():
        b, scheme, seed, *kind = V.find(n); kit.make(n.split('.')[0] + '_wreck' + n[len(n.split('.')[0]):], wreck(b, n), scheme, seed, *kind, size=512)
