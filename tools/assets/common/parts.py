# What a collection holds: levels, moving parts, places, bones. The one spot where names are given a meaning.
import bpy, re
from mathutils import Vector
from . import scene

# Kinds, as src/render/pack.hpp has them.
FIXED, TURRET, GUN, BARREL, WHEEL, TRACK, SCREW, TRAIL, HATCH = range(9)
STEMS = {'hull': FIXED, 'body': FIXED, 'turret': TURRET, 'gun': GUN, 'barrel': BARREL, 'wheel': WHEEL, 'track': TRACK, 'screw': SCREW, 'trail': TRAIL, 'leg': TRAIL, 'hatch': HATCH}
LIMITS = {                                                      # triangles at most in levels 0 to 3; ASSETS.md
    'man': (2800, 730, 160, 40), 'near man': (10000, 2800, 730, 160, 40), 'near horse': (10000, 3000, 900, 200, 50), 'horse': (3000, 900, 200, 50), 'gun': (5000, 1500, 350, 90), 'vehicle': (9000, 2500, 600, 140),
    'aircraft': (9000, 2500, 600, 140), 'house': (2500, 700, 150, 30), 'tree': (2500, 600, 120, 24), 'small': (1500, 400, 100, 24), 'big': (12000, 4000, 900, 200), 'broken': (4500, 1500, 300, 60), 'landmark': (20000, 9000, 1200, 320), 'ship': (12000, 3500, 800, 150)}

def plain(name): return re.sub(r'\.\d{3}$', '', name)
def name_of(o): return o.get('part') or plain(re.sub(r'_lod\d$', '', plain(o.name)))
def kind_of(name):
    m = re.match(r'(hull|body|turret|gun|barrel|wheel|track|screw|trail|leg|hatch)(_|$)', name)
    return STEMS[m[1]] if m else None

def levels_of(coll):
    """{level: [objects]} from child collections NAME_0 .. NAME_3, or all of the collection as level 0."""
    out = {}
    for c in coll.children:
        m = re.search(r'_(\d)$', plain(c.name))
        if m: out[int(m[1])] = [o for o in c.all_objects if o.type == 'MESH']
    if not out: out[0] = [o for o in coll.all_objects if o.type == 'MESH']
    return {k: v for k, v in sorted(out.items()) if v}

class Part:
    def __init__(self, name, kind, o, parent):
        w = scene.world(o)
        r = w.to_3x3().normalized()
        self.name, self.kind, self.parent, self.pivot = name, kind, parent, w.translation.copy()
        self.axis = {TURRET: r.col[2], GUN: -r.col[1], WHEEL: r.col[1], SCREW: r.col[0]}.get(kind, r.col[2]).copy()    # a gun turned about it by + goes up; a wheel rolls forward
        self.ahead = r.col[0].copy()
        if kind == WHEEL and self.axis.y < 0: self.axis = -self.axis           # the same wheel turned round for the other side rolls forward too
        self.size = 0.0
        self.stow = list(o.get('stow', [0] * 6))
        self.arc = list(o.get('arc', [-360, 360] if kind == TURRET else [-8, 30] if kind == GUN else [0, 0]))
        if kind == WHEEL: self.size = o.get('radius', 0) or max(o.dimensions.x, o.dimensions.z) / 2
        if kind == TRACK: self.size = o.get('pitch', 0)
        if kind == BARREL: self.size = o.get('recoil', 0.3)

def parts_of(objects):
    """Moving parts of level 0, parents first, and for every object the number of its part."""
    parts, number = [], {}
    def moves(o): return kind_of(name_of(o)) is not None or 'stow' in o
    def of(o):
        while o and not (o.type == 'MESH' and moves(o)): o = o.parent
        if not o: return ensure_hull()
        n = name_of(o)
        if n in number: return number[n]
        parent = of(o.parent) if o.parent else (-1 if (kind_of(n) in (FIXED, None) and not number) else ensure_hull(n))
        number[n] = len(parts)
        k = kind_of(n)
        parts.append(Part(n, FIXED if k is None else k, o, parent))
        return number[n]
    def ensure_hull(but=None):
        for n in ('hull', 'body'):
            if n in number: return number[n]
        for o in objects:
            if name_of(o) in ('hull', 'body') and name_of(o) != but: return of(o)
        if '' not in number:
            number[''] = len(parts)
            p = Part.__new__(Part)
            p.name, p.kind, p.parent, p.pivot, p.axis, p.ahead, p.size, p.stow, p.arc = 'hull', FIXED, -1, Vector((0, 0, 0)), Vector((0, 0, 1)), Vector((1, 0, 0)), 0.0, [0] * 6, [0, 0]
            parts.append(p)
        return number['']
    for o in objects: of(o)
    return parts, of

def part_index(parts, of, o):
    """The part of an object in a further level: by name, else by what it hangs on."""
    q = o
    while q:
        n = name_of(q)
        for i, p in enumerate(parts):
            if p.name == n: return i
        q = q.parent
    return 0

def places_of(coll, parts):
    out = []
    for o in coll.all_objects:
        if o.type != 'EMPTY': continue
        w = scene.world(o)
        bone = o.parent_bone if o.parent and o.parent_type == 'BONE' else ''
        i, q = 0, o.parent
        while q:
            hit = [k for k, p in enumerate(parts) if p.name == name_of(q)]
            if hit: i = hit[0]; break
            q = q.parent
        out.append({'name': name_of(o), 'clip': str(o.get('clip', '')), 'part': i, 'bone': bone, 'at': list(w.translation), 'ahead': list(w.to_3x3().normalized().col[0])})
    return out
