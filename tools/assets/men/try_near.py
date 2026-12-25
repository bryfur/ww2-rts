"""Men as one sees them from near by, in Blender's light, without the game:
    tools/assets/blender tools/assets/men/try_near.py OUT PAGE NAME[.VARIANT][,NAME...] [LEVEL] [CLIP@PHASE] [YAW:TILT:X:Y:Z:SIZE ...]
The men stand side by side, a metre apart. PAGE: one of armies.ARMIES. The painted page is kept in out/near."""
import os, sys, math, time
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here), sys.path.append(os.path.join(here, '..'))
import bpy
import numpy as np
from common import scene
import kit, skel, moves, armies, view, dress

a = sys.argv[sys.argv.index('--') + 1:]
out, page, names = a[0], a[1], a[2].split(',')
q, clip = int(a[3]) if len(a) > 3 else 0, a[4] if len(a) > 4 else 'Stand@0.2'
views = [tuple(map(float, v.split(':'))) for v in a[5:]] or [(20, 5, 0, 0, 0.9, 1.05 * len(names) + 0.9), (200, 5, 0, 0, 0.9, 1.05 * len(names) + 0.9)]
t = time.time()
scene.clean()
w = armies.ARMIES[page]()
print(f'shapes {time.time() - t:.0f} s, {w.px} texels a metre'); t = time.time()
base, surf = w.pictures(page)
print(f'painted {time.time() - t:.0f} s'); t = time.time()


def image(name, p, space):
    i = bpy.data.images.new(name, 2048, 2048, alpha=True, float_buffer=False)
    i.colorspace_settings.name, i.alpha_mode = space, 'CHANNEL_PACKED'
    i.pixels.foreach_set(p[::-1].astype(np.float32).ravel())
    i.filepath_raw, i.file_format = f'{out}-{name}.png', 'PNG'
    i.save()
    return i


B, S = image('base', base, 'sRGB'), image('surf', surf, 'Non-Color')
m = bpy.data.materials.new('men')
m.use_nodes = True
N, L = m.node_tree.nodes, m.node_tree.links.new
bs = N['Principled BSDF']


def node(kind, **v):
    n = N.new(kind)
    for k, x in v.items():
        setattr(n, k, x)
    return n


uv = node('ShaderNodeUVMap', uv_map='uv')
tb, ts = node('ShaderNodeTexImage', image=B), node('ShaderNodeTexImage', image=S)
L(uv.outputs[0], tb.inputs[0]), L(uv.outputs[0], ts.inputs[0])
vc, gm = node('ShaderNodeVertexColor', layer_name='col'), node('ShaderNodeGamma')
gm.inputs[1].default_value = 2.2
mul, up = node('ShaderNodeMix', data_type='RGBA', blend_type='MULTIPLY'), node('ShaderNodeMix', data_type='RGBA', blend_type='MULTIPLY')
A, U = [i for i in mul.inputs if i.type == 'RGBA'], [i for i in up.inputs if i.type == 'RGBA']
mul.inputs[0].default_value = up.inputs[0].default_value = 1
L(vc.outputs[0], gm.inputs[0]), L(tb.outputs[0], A[0]), L(gm.outputs[0], A[1])
L([o for o in mul.outputs if o.type == 'RGBA'][0], U[0])
U[1].default_value = (1.5, 1.5, 1.5, 1)
L([o for o in up.outputs if o.type == 'RGBA'][0], bs.inputs['Base Color']), L(tb.outputs[1], bs.inputs['Roughness'])
sep, com, nm, inv = node('ShaderNodeSeparateColor'), node('ShaderNodeCombineColor'), node('ShaderNodeNormalMap', uv_map='uv'), node('ShaderNodeMath', operation='SUBTRACT')
inv.inputs[0].default_value = 1
L(ts.outputs[0], sep.inputs[0]), L(sep.outputs[0], com.inputs[0]), L(ts.outputs[1], inv.inputs[1]), L(inv.outputs[0], com.inputs[1])
com.inputs[2].default_value = 0.95
L(com.outputs[0], nm.inputs['Color']), L(nm.outputs[0], bs.inputs['Normal'])
c = scene.collection('Man')
name, _, ph = clip.partition('@')
mv = moves.MOVES[name.partition('.')[0]][int(name.partition('.')[2] or 0)]
s = mv.solve()
looks = w.looks(dress.LOOKS)
for i, n in enumerate(names):
    k, _, v = n.partition('.')
    mesh = looks[k][int(v or 0)](q)
    print(n, mesh.triangles(), 'triangles')
    o = kit.to_blender(mesh, n, {'men': m}, skel.BONES, c, game=True)
    view.posed(o, s[int(float(ph or 0) * len(s) + 5 * i * (len(names) > 1)) % len(s)], at=(0, (i - (len(names) - 1) / 2) * 1.05, 0))
    o.hide_render = True
print(f'men {time.time() - t:.0f} s')
view.scene(int(min(2600, 520 * len(names) + 300)), 1000, 16, sun=(42, 160))
bpy.context.scene.render.resolution_y = int(bpy.context.scene.render.resolution_x * 1.95 / views[0][5]) if a[5:] == [] else 1000
for i, (yaw, tilt, x, y, z, size) in enumerate(views):
    view.camera((x, y, z), yaw, tilt, 12, ortho=size)
    view.shoot(f'{out}-{i}.png')
