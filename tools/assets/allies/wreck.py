"""Burnt-out vehicles, from the living ones: NAME_wreck. The same way as tools/assets/axis/wreck.py and with its materials, so that all wrecks look of one
hand: cloth, leather and stowage are gone, the paint is ash, soot and rust, the lids stand open, the turret sits askew with its gun hanging, a track lies
on the ground, what had tyres sits on its rims. Nobody lies about. Half the texture of the living.
  tools/assets/blender tools/assets/allies/wreck.py T26 [--look]"""
import sys, os; H = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, H)
import importlib, importlib.util, random
import kit, wheeled, sheet
from kit import *

SCRIPTS = {'T26': ('t26',), 'Bt7': ('bt',), 'SovietTruck': ('trucks_su',), 'R35': ('r35',), 'H39': ('h39',), 'A13': ('cruisers', 'A13'), 'Mk6': ('mk6',), 'T28': ('t28',), 'Ba10': ('ba',), 'S35': ('s35',),
           'B1bis': ('b1bis',), 'Matilda2': ('matilda2',), 'Carrier': ('carrier',)}
THROWN = {'T26': ('track_r', -1), 'Bt7': ('track_l', -1), 'H39': ('track_l', 1), 'A13': ('track_r', -1), 'Carrier': ('track_r', 1), 'T28': ('track_l', -1)}      # which track has come off, and whether it lies behind or before


def theirs():
    """the module of the other family, with its own kit.py, which must not be taken for ours"""
    axis = os.path.join(H, '..', 'axis'); ours = {n: sys.modules.pop(n) for n in ('kit', 'paint') if n in sys.modules}; sys.path.insert(0, axis)
    spec = importlib.util.spec_from_file_location('axis_wreck', os.path.join(axis, 'wreck.py')); w = importlib.util.module_from_spec(spec); spec.loader.exec_module(w)
    sys.path.remove(axis); sys.modules['axis_wreck'] = w; sys.modules['axis_kit'], sys.modules['axis_paint'] = sys.modules.pop('kit'), sys.modules.pop('paint'); sys.modules.update(ours); return w      # still listed, so that finish() notes what the wreck was made from


def cloth(m, gone, top):
    """drop the faces made of what burns, small loose fittings on the hull, and aerials"""
    keep = [i for i, q in enumerate(m.mat) if q not in gone and not (m.deep[i] == 0 and m.name == 'hull') and max(m.v[j].z for j in m.f[i]) < top]; new = {i: k for k, i in enumerate(keep)}
    for a in ('f', 'mat', 'smooth', 'plate', 'size', 'deep'): setattr(m, a, [getattr(m, a)[i] for i in keep])
    for a in ('far', 'mid', 'only_far'):
        if hasattr(m, a): setattr(m, a, {new[i] for i in getattr(m, a) if i in new})


def lay_track(M, name, way, rnd):
    """the chain on the ground: from under the wheels out behind (way -1) or before, bending outwards"""
    outline, y0, y1, thick = M.slab; s = 1 if name == 'track_l' else -1; pitch = M.props[name].pop('pitch', .12); w = (y1 - y0) / 2; end = max(abs(p[0]) for p in outline)
    m = M.parts[name] = Mesh(name); m.model = M; x, y, most = -way * end * .35, s * (y0 + y1) / 2, rnd.uniform(.30, .50)
    with m.of('track'):
        for i in range(int((end * 1.35 + 1.6) / pitch)):
            a = most * min(1.0, max(0.0, (x * way - end * .8) / 1.2))                # straight under the wheels, then turning away
            with m.at((x, y, rnd.uniform(0, .006)), rz=math.degrees(s * way * a)): m.box(-pitch * .46, pitch * .46, -w, w, 0, thick + .012, False, .008)
            x += way * math.cos(a) * pitch; y += s * math.sin(a) * pitch
    M.thrown = name


def wreck(M, kind):
    from types import SimpleNamespace as As
    W = theirs()                                                                   # their fires() looks at a vehicle of their kit: ours in that shape
    W.materials(As(parts={n: As(heap={'main': {'verts': m.v}}, pivot=m.origin) for n, m in M.parts.items()}, tracks=M.slab is not None), kind)
    rnd = random.Random(kind); tracked = M.slab is not None; paint = W.paint
    turned = {**W.TURNED, 'glass': 'dark', 'black': 'dark', 'sacking': 'char'}; gone = (W.GONE | {'blue', 'canvas', 'leather'}) - {'glass', 'black'}
    top = max(m.v[i].z for m in M.parts.values() for f, d in zip(m.f, m.deep) if 2 <= d < 9 for i in f)
    for m in M.parts.values(): cloth(m, gone, top + .35)
    M.materials = {k: paint.material(turned.get(k, 'dark')) for k in {q for m in M.parts.values() for q in m.mat} | {'track', 'dark', 'canvas'}}
    if kind in THROWN: lay_track(M, *THROWN[kind], rnd)

    def move(names, t):
        for n in names:
            m = M.parts.get(n)
            if m: m.v = [t @ p for p in m.v]; m.origin = t @ m.origin
        r = t.to_3x3().to_euler('XYZ').z
        M.places[:] = [(a, t @ p, on, turn + r) if on in names else (a, p, on, turn) for a, p, on, turn in M.places]
    under = lambda n: [n] + [q for k, p in M.parent.items() if p == n for q in under(k)]
    about = lambda c, r: Matrix.Translation(c) @ r @ Matrix.Translation(-c); R = lambda deg, ax: Matrix.Rotation(math.radians(deg), 4, ax)
    for n in [k for k in M.parts if k.startswith('hatch_')]:                       # the lids thrown open, not all as far
        far = M.props[n].pop('stow')[3:]; k = rnd.uniform(.75, 1.15); move([n], about(M.parts[n].origin.copy(), R(far[2] * k, 'Z') @ R(far[1] * k, 'Y') @ R(far[0] * k, 'X')))
    for n in [k for k in M.parts if k.startswith('gun')]:                          # guns hang
        move(under(n), about(M.parts[n].origin.copy(), R(rnd.uniform(5, 9), 'Y')))
    for n in [k for k in M.parts if k.startswith('turret')]:
        c = M.parts[n].origin.copy(); arc = M.props[n].get('arc'); yaw = rnd.uniform(*arc) * .7 if arc else rnd.choice((-1, 1)) * rnd.uniform(18, 75)
        move(under(n), Matrix.Translation(V((rnd.uniform(-.06, .06), rnd.uniform(-.05, .05), .02))) @ about(c, R(rnd.uniform(-2.5, 2.5), 'X') @ R(rnd.uniform(-2, 2), 'Y') @ R(yaw, 'Z')))
    if not tracked:                                                                # on the rims
        sink = 0
        for n, m in M.parts.items():
            if not n.startswith(('wheel_', 'spare_')): continue
            o = m.origin; r = max(math.hypot(p.x - o.x, p.z - o.z) for p in m.v); sink = max(sink, r * .2 if n.startswith('wheel_') else 0); m.v = [V((o.x + (p.x - o.x) * .8, p.y, o.z + (p.z - o.z) * .8)) for p in m.v]
        d = V((0, 0, -sink)); move(list(M.parts), Matrix.Translation(d)); M.copies = [(n, of, o + d, t, p) for n, of, o, t, p in M.copies]
    M.name = kind + '_wreck'; M.flags = {'aside': 1}; M.size = 512
    return M


def make(kind='T26'):
    script, *a = SCRIPTS[kind]; wheeled.BED = 'wood'
    try: return wreck(importlib.import_module(script).make(*a), kind)
    finally: wheeled.BED = 'paint'


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sheet.done(make(*[a for a in sheet.args() if a and a[0] != '-']), 5.5)
