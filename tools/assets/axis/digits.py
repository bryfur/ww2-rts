"""The numbers of tanks: models Digit_<style>_<0 to 9>, 1 m high, flat, upright in the y-z plane, looking along +x, 5 mm before x = 0; the game sets up to three of them, scaled, at the
places number_<letter>_<height in cm>_<style> of a tank. Styles: 0 white; 1 white on a black plate with pointed ends (Plate_1, 2.2 m wide, at x = 0), as on German tanks in 1939; 2 red edged with white; 3 yellow.
Drawn as strokes of our own, no font.   tools/assets/blender tools/assets/axis/digits.py [--draft]"""
import sys, os; H = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, H); sys.path.insert(0, os.path.join(H, '..'))
import bpy, math
import kit, paint
from mathutils import Vector

L, R, T, B, C = -.20, .20, .42, -.42, .12
O = lambda l, b, r, t, c=C: [(l + c, t), (r - c, t), (r, t - c), (r, b + c), (r - c, b), (l + c, b), (l, b + c), (l, t - c)]
SIX = [(R, T - C), (R - C, T), (L + C, T), (L, T - C), (L, B + C), (L + C, B), (R - C, B), (R, B + C), (R, -.06), (R - C, .06), (L, .06)]
SHAPES = {      # strokes: (points (to the right, up), closed)
    '0': [(O(L, B, R, T), 1)], '1': [([(-.14, .24), (.04, T), (.04, B)], 0)],
    '2': [([(L, T - C - .04), (L, T - C), (L + C, T), (R - C, T), (R, T - C), (R, .12), (L, B), (R + .06, B)], 0)],
    '3': [([(L, T - C), (L + C, T), (R - C, T), (R, T - C), (R, .03 + C), (R - C, .03), (R, .03 - C), (R, B + C), (R - C, B), (L + C, B), (L, B + C)], 0), ([(R - C + .01, .03), (-.08, .03)], 0)],
    '4': [([(.08, B), (.08, T), (L - .02, -.16), (R + .06, -.16)], 0)],
    '5': [([(R, T), (L, T), (L, .08), (R - C, .08), (R, .08 - C), (R, B + C), (R - C, B), (L + C, B), (L, B + C)], 0)],
    '6': [(SIX, 0)], '7': [([(L, T), (R, T), (-.06, B)], 0)],
    '8': [(O(L + .02, .03, R - .02, T, .10), 1), (O(L, B, R, .03, .11), 1)], '9': [([(-x, -z) for x, z in SIX], 0)]}


def stroke(p, pts, closed, t, x, mat):
    """A line of width t with mitred corners, as flat quads at the distance x."""
    n = len(pts); P = [Vector(q) for q in pts]; side = []
    for i in range(n):
        a = (P[i] - P[i - 1]).normalized() if closed or i else None; b = (P[(i + 1) % n] - P[i]).normalized() if closed or i < n - 1 else None
        a = a or b; b = b or a; m = Vector((-(a + b).y, (a + b).x)).normalized(); k = t / 2 / max(.80, m.dot(Vector((-a.y, a.x)))); e = Vector((0, 0)) if closed or 0 < i < n - 1 else (-a if i == 0 else b) * 0
        side.append((P[i] + m * k + e, P[i] - m * k + e))
    for i in range(n if closed else n - 1):
        (a, b), (c, d) = side[i], side[(i + 1) % n]; x += .00012; p.poly([(x, *a), (x, *b), (x, *d), (x, *c)], mat)


def plain(name, rgb):
    """Old paint: a little uneven, chipped at random; no dust from the ground, since the number has no place of its own."""
    m = bpy.data.materials.new(name); m.use_nodes = True; n = paint.Nodes(m.node_tree); b = m.node_tree.nodes['Principled BSDF']; pos = m.node_tree.nodes.new('ShaderNodeNewGeometry').outputs['Position']
    n.put(b.inputs['Base Color'], n.scale(paint.lin(rgb), n.add(.80, n.mul(n.noise(pos, 5, 4), .36)))); b.inputs['Roughness'].default_value = .8; paint._mats[name] = m


def main():
    kit.new_scene(); [plain(*q) for q in (('white', (.80, .795, .76)), ('red', (.56, .13, .10)), ('yellow', (.78, .64, .20)), ('black', (.10, .10, .105)))]; cols = []
    def model(name, draw):
        v = kit.Vehicle(name, 0); p = v.part('body'); draw(p); c = kit.collection(name); o = bpy.data.objects.new('body', kit.mesh_of(p, 'main')); c.objects.link(o); o['part'] = 'body'; c['thin'] = 1; cols.append(c)
        print(f'MADE {name}: {len(o.data.polygons)} faces; {min(q.co.y for q in o.data.vertices):.2f}..{max(q.co.y for q in o.data.vertices):.2f} wide, {min(q.co.z for q in o.data.vertices):.2f}..{max(q.co.z for q in o.data.vertices):.2f} high')
    for style, mat in enumerate(('white', 'white', 'red', 'yellow')):
        for d, strokes in SHAPES.items():
            def draw(p):
                for j, (q, closed) in enumerate(strokes):
                    e = j * .0025                                # strokes that cross lie a hair apart, or the crossing bakes black
                    if style == 2: stroke(p, q, closed, .235, .003 + e * .3, 'white')
                    stroke(p, q, closed, .15 if style != 1 else .13, .0065 + e if style == 2 else .005 + e, mat)
            model(f'Digit_{style}_{d}', draw)
    model('Plate_1', lambda p: p.poly([(0, y, z) for y, z in ((-1.1, -.5), (.80, -.5), (1.1, .5), (-.80, .5))], 'black'))
    if 'look' in sys.argv:
        import looks
        looks.stage(); out = os.path.abspath('out/assets/axis/look/digits.png')
        for i, c in enumerate(cols):
            for o in c.objects: o.location = (.01, -4 + (i % 10) * .85, 3.6 - (i // 10) * 1.15) if i < 40 else (0, .0, 6)
        b = bpy.data.objects.new('board', bpy.data.meshes.new('board')); b.data.from_pydata([(0, -6, -2), (0, 6, -2), (0, 6, 8), (0, -6, 8)], [], [(0, 1, 2, 3)]); bpy.context.scene.collection.objects.link(b); plain('board', (.36, .38, .39)); b.data.materials.append(paint._mats['board'])
        return looks.shot(out, (30, -.2, 3), (0, -.2, 3), 1000, 800, ortho=9.5)
    from common import finish
    finish(cols, family='axis', name='digits', kind='small', size=256, ground=False, sheet=False)


main()
