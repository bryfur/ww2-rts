"""One man of near.py by himself, in Blender's light:  tools/assets/blender tools/assets/men/try_near.py OUT [LEVEL] [FACE] [CLIP@PHASE] [YAW:TILT:X:Y:Z:SIZE ...]
SEWN=folder takes the clothes from there. Without a view the front, the side and the back."""
import os, sys, math, time
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here), sys.path.append(os.path.join(here, '..'))
import bpy
import numpy as np
from common import scene
import kit, skel, moves, near, view
import dress

a = sys.argv[sys.argv.index('--') + 1:]
out, q, face, clip = a[0], int(a[1]) if len(a) > 1 else 0, int(a[2]) if len(a) > 2 else 0, a[3] if len(a) > 3 else 'Stand@0.2'
views = [tuple(map(float, v.split(':'))) for v in a[4:]] or [(35, 5, 0, 0, 0.9, 1.95), (120, 5, 0, 0, 0.9, 1.95), (205, 5, 0, 0, 0.9, 1.95)]
t = time.time()
scene.clean()
g = near.German()
print(f'shapes {time.time() - t:.0f} s, page {g.page.used} of {g.page.n} rows'); t = time.time()
keep = os.environ.get('PAGE', out + '-page.npz')
if os.path.exists(keep) and 'PAGE' in os.environ:
    base, surf = np.load(keep)['base'], np.load(keep)['surf']
else:
    g.paint()
    base, surf = g.page.pictures()
    np.savez(keep, base=base.astype(np.float16), surf=surf.astype(np.float16))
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
T = m.node_tree; N, L = T.nodes, T.links.new
bs = N['Principled BSDF']
def node(k, **v):
    n = N.new(k)
    for a_, b_ in v.items():
        setattr(n, a_, b_)
    return n
uv = node('ShaderNodeUVMap', uv_map='uv')
tb, ts = node('ShaderNodeTexImage', image=B), node('ShaderNodeTexImage', image=S)
L(uv.outputs[0], tb.inputs[0]), L(uv.outputs[0], ts.inputs[0])
vc = node('ShaderNodeVertexColor', layer_name='col')
mul = node('ShaderNodeMix', data_type='RGBA', blend_type='MULTIPLY')
mul.inputs[0].default_value = 1
rgba = [i for i in mul.inputs if i.type == 'RGBA']
gm = node('ShaderNodeGamma'); gm.inputs[1].default_value = 2.2
L(vc.outputs[0], gm.inputs[0]), L(tb.outputs[0], rgba[0]), L(gm.outputs[0], rgba[1])
L([o for o in mul.outputs if o.type == 'RGBA'][0], bs.inputs['Base Color'])
L(tb.outputs[1], bs.inputs['Roughness'])
sep, com, nm = node('ShaderNodeSeparateColor'), node('ShaderNodeCombineColor'), node('ShaderNodeNormalMap', uv_map='uv')
inv = node('ShaderNodeMath', operation='SUBTRACT'); inv.inputs[0].default_value = 1
L(ts.outputs[0], sep.inputs[0]), L(sep.outputs[0], com.inputs[0]), L(ts.outputs[1], inv.inputs[1]), L(inv.outputs[0], com.inputs[1])
com.inputs[2].default_value = 0.95
L(com.outputs[0], nm.inputs['Color']), L(nm.outputs[0], bs.inputs['Normal'])
c = scene.collection('Man')
mesh = g.rifleman(face)(q)
print('triangles', mesh.triangles())
from collections import Counter
print(Counter(mesh.kinds))
o = kit.to_blender(mesh, 'man', {'men': m}, skel.BONES, c, game=True)
print(f'man {time.time() - t:.0f} s')
name, _, ph = clip.partition('@')
mv = moves.MOVES[name.partition('.')[0]][int(name.partition('.')[2] or 0)]
s = mv.solve()
rt = s[int(float(ph or 0) * len(s)) % len(s)] if name != 'Rest' else None
if clip.startswith('Rest'):
    p = o
else:
    p = view.posed(o, rt)
o.hide_render = p is not o
view.scene(760, 1000, 16, sun=(42, 160))
for i, (yaw, tilt, x, y, z, size) in enumerate(views):
    view.camera((x, y, z), yaw, tilt, 8, ortho=size)
    view.shoot(f'{out}-{i}.png')
