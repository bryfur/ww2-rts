# The sheet of a finished model, drawn from the file that goes into the game: front, side, above, three quarters beside a man of
# 1.75 m; its levels of detail; movements or the road position; and how large it is on the screen from 60 m, 250 m, 900 m and 2 km.
import bpy, math, os
import numpy as np
from mathutils import Vector, Matrix
from . import scene, wm as wm_, bake

CELL = (640, 440)
ENGINE = 'CYCLES'                                               # Eevee takes as long on bryan-cc and loses the shade under a tank

def bsdf(m):
    m.use_nodes = True
    return next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')

def material(w, i):
    m = bpy.data.materials.new('sheet')
    b, t = bsdf(m), m.node_tree
    for what in ('base', 'surf'):
        px = w.texture(i, what)
        img = bpy.data.images.new(what, px.shape[1], px.shape[0], alpha=True, float_buffer=False)
        img.colorspace_settings.name = 'sRGB' if what == 'base' else 'Non-Color'
        img.alpha_mode = 'CHANNEL_PACKED'
        img.pixels.foreach_set(px.ravel()); img.update()
        n = t.nodes.new('ShaderNodeTexImage'); n.image = img
        if what == 'base': base = n; t.links.new(n.outputs[1], b.inputs['Alpha'])
        else:
            s = t.nodes.new('ShaderNodeSeparateColor'); t.links.new(n.outputs[0], s.inputs[0])
            t.links.new(s.outputs[0], b.inputs['Roughness']), t.links.new(s.outputs[1], b.inputs['Metallic'])
            k = t.nodes.new('ShaderNodeMix'); k.data_type, k.blend_type = 'RGBA', 'MULTIPLY'; k.inputs[0].default_value = 0.75
            t.links.new(base.outputs[0], k.inputs[6]), t.links.new(s.outputs[2], k.inputs[7]), t.links.new(k.outputs[2], b.inputs['Base Color'])
    return m

def mesh(p, n, uv, idx, mat):
    me = bpy.data.meshes.new('sheet')
    me.from_pydata(p.tolist(), [], idx.tolist())
    me.materials.append(mat)
    u = me.uv_layers.new(name='uv'); u.data.foreach_set('uv', uv[idx.ravel()].astype(np.float32).ravel())
    me.normals_split_custom_set_from_vertices(n.tolist())
    return bake.link(bpy.data.objects.new('sheet', me))

def dummy(at):
    """A man of 1.75 m, grey."""
    m = bpy.data.materials.new('man')
    b = bsdf(m); b.inputs['Base Color'].default_value, b.inputs['Roughness'].default_value = (0.30, 0.27, 0.22, 1), 0.9
    out = [scene.box((0.24, 0.42, 0.62), (0, 0, 1.15), m, 0.06), scene.lathe([(-0.12, 0.02), (-0.08, 0.08), (0.02, 0.10), (0.10, 0.07), (0.12, 0.01)], 12, 'z', (0, 0, 1.63), m)]
    for s in (-1, 1): out += [scene.box((0.15, 0.15, 0.86), (0, s * 0.10, 0.43), m, 0.03), scene.box((0.11, 0.10, 0.62), (0, s * 0.27, 1.12), m, 0.03)]
    o = bake.link(bpy.data.objects.new('man', scene.join(out))); o.matrix_basis = Matrix.Translation(at)
    return o

def render(objs, cam, size, samples=48):
    s = bpy.context.scene
    for o in s.collection.all_objects: o.hide_render = not (o in objs or o.name.startswith(('sun', 'ground')))
    s.camera = cam
    s.render.resolution_x, s.render.resolution_y, s.render.resolution_percentage = size[0], size[1], 100
    s.eevee.taa_render_samples = 32
    s.cycles.samples, s.cycles.use_denoising = min(samples, 14) if scene.slow() else samples, True
    s.render.image_settings.file_format = 'PNG'
    f = os.path.join(bpy.app.tempdir, 'cell.png'); s.render.filepath = f
    bpy.ops.render.render(write_still=True)
    i = bpy.data.images.load(f, check_existing=False); i.colorspace_settings.name = 'Non-Color'
    px = np.empty(size[0] * size[1] * 4, np.float32); i.pixels.foreach_get(px); bpy.data.images.remove(i)
    return px.reshape(size[1], size[0], 4)[..., :3].copy()

def camera(look, frm, ortho=0.0, fov=0.4, cam=None):
    cam = cam or bake.link(bpy.data.objects.new('cam', bpy.data.cameras.new('cam')))
    cam.data.type = 'ORTHO' if ortho else 'PERSP'
    if ortho: cam.data.ortho_scale = ortho
    else: cam.data.sensor_fit, cam.data.angle = 'VERTICAL', fov
    cam.data.clip_end, cam.data.clip_start = 10000, 0.01
    d = Vector(look) - Vector(frm)
    cam.matrix_basis = Matrix.Translation(frm) @ d.to_track_quat('-Z', 'Y').to_matrix().to_4x4()
    return cam

told = []
def letters(img, text, x, y, size=20):
    """Text into a picture (first row at the bottom), dark on light."""
    try:
        import blf, imbuf
        h, w = 34, min(img.shape[1] - x, 620)
        b = imbuf.new((w, h))
        blf.size(0, size); blf.color(0, 1, 1, 1, 1); blf.position(0, 2, 9, 0)
        with blf.bind_imbuf(0, b): blf.draw_buffer(0, text)
        with b.with_buffer() as v: a = np.array(v, np.uint8).reshape(h, w, -1)[..., :3].max(2) / 255.0
    except Exception as e:
        if not told: print('no letters on the sheet:', e); told.append(1)
        return
    img[y:y + h, x:x + w] = img[y:y + h, x:x + w] * (1 - a[..., None]) + np.array([0.06, 0.07, 0.08]) * a[..., None]

def draw(path, out):
    w = wm_.Wm(path)
    s = bpy.context.scene
    s.render.engine = ENGINE
    for o in list(s.collection.all_objects): o.hide_render = True
    s.world.use_nodes = True
    bg = next(n for n in s.world.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value, bg.inputs[1].default_value = (0.62, 0.72, 0.85, 1), 0.75
    sun = bake.link(bpy.data.objects.new('sun', bpy.data.lights.new('sun', 'SUN'))); sun.data.energy, sun.data.angle, sun.data.color = 3.6, 0.02, (1, 0.93, 0.82)
    sun.matrix_basis = Vector((-0.45, 0.55, -0.62)).to_track_quat('-Z', 'Y').to_matrix().to_4x4()
    gm = bpy.data.materials.new('ground')
    b = bsdf(gm); b.inputs['Base Color'].default_value, b.inputs['Roughness'].default_value = (0.24, 0.25, 0.13, 1), 1
    me = bpy.data.meshes.new('ground'); r = 3000; me.from_pydata([(-r, -r, 0), (r, -r, 0), (r, r, 0), (-r, r, 0)], [], [(0, 1, 2, 3)]); me.materials.append(gm)
    bake.link(bpy.data.objects.new('ground', me))
    mats = [material(w, i) for i in range(len(w.h['textures']))]
    from .finish import DRAFT
    CELL = (384, 264) if DRAFT else globals()['CELL']
    W, H = CELL
    cam = camera((0, 0, 0), (1, 1, 1))
    rows = []
    blank = lambda: np.full((H, W, 3), 0.5, np.float32)
    for j, m in enumerate(w.h['models']):
        rest = 'Stand' if m['skeleton'] else None
        def show(i, **k): p, n, uv, idx, t = w.posed(j, i, clip=k.pop('clip', rest), **k); return mesh(p, n, uv, idx, mats[t])
        first = show(0)
        co = np.empty(len(first.data.vertices) * 3, np.float32); first.data.vertices.foreach_get('co', co); co = co.reshape(-1, 3)
        lo, hi = co.min(0), co.max(0)
        c, d = (lo + hi) / 2, hi - lo
        c[2] = (max(lo[2], 0) + hi[2]) / 2
        span = float(np.linalg.norm(d))
        wide = 1.12 * max(d[0], d[1], d[2] * W / H, 0.5)
        cells = [render([first], camera(c, c + np.array([50 + span, 0, 0]), wide, cam=cam), CELL), render([first], camera(c, c + np.array([0, -50 - span, 0]), wide, cam=cam), CELL),
                 render([first], camera(c, c + np.array([0, -0.001, 50 + span]), max(wide, 1.12 * d[1] * W / H), cam=cam), CELL)]
        man = dummy((hi[0] * 0.35, lo[1] - 0.9 - 0.05 * d[1], 0))
        far = max(span * 1.55, 5.0)
        cells.append(render([first, man], camera(c + np.array([0, -0.2 * d[1], 0]), c + np.array([0.72, -0.62, 0.42]) * far, fov=0.5, cam=cam), CELL))
        for q, text in zip(cells, (f"{m['name']} from the front  {d[1]:.2f} m wide, {hi[2]:.2f} m high", f'from the right  {d[0]:.2f} m long', 'from above', 'beside a man of 1.75 m')): letters(q, text, 8, H - 34)
        rows.append(np.concatenate(cells, 1))
        cells, levels = [], []
        for i in range(4):
            if i >= len(m['levels']): cells.append(blank()); continue
            o = first if i == 0 else show(i); levels.append(o)
            q = render([o], camera(c, c + np.array([0.62, -0.55, 0.62]) * max(span * 1.45, 3.2), fov=0.5, cam=cam), CELL)
            letters(q, f"_{i}: {m['levels'][i]['triangles']} triangles" + (f", outline {min(m['levels'][i]['fit']):.0%}" if 'fit' in m['levels'][i] else ''), 8, H - 34); cells.append(q)
        rows.append(np.concatenate(cells, 1))
        extra = []
        if m['skeleton']:
            sk = next(q for q in w.h['skeletons'] if q['name'] == m['skeleton'])
            if j == 0: extra = [(k['name'], dict(clip=k['name'], phase=0.3 if k['loop'] else 0.97)) for k in sk['clips']]
        else:
            if any(any(p['stow']) for p in m['parts']): extra.append(('on the road', dict(stow=1.0)))
            if any(p['kind'] in (1, 2) for p in m['parts']): extra.append(('turned 40 and raised 15 degrees, recoil', dict(aim=0.7, pitch=0.26, recoil=1.0)))
        while len(extra) % 4: extra.append(None)
        for a in range(0, len(extra), 4):
            cells = []
            for e in extra[a:a + 4]:
                if not e: cells.append(blank()); continue
                o = show(0, **e[1])
                q = render([o], camera(c * np.array([1, 1, 0.8]), c + np.array([0.62, -0.62, 0.45]) * max(span * 1.6, 3.6), fov=0.5, cam=cam), CELL, 24)
                letters(q, e[0], 8, H - 34); cells.append(q); bpy.data.objects.remove(o)
            rows.append(np.concatenate(cells, 1))
        cells = []                                              # as on a screen 1080 high, enlarged four times
        for dist, i in ((60, 0), (250, 1), (900, 2), (2000, 3)):
            k = min(1.0, max(0.0, (math.log10(dist) - 2.6) / 3.3)); pitch = 0.5 + k * k * (3 - 2 * k)
            px = (W // 4, H // 4)
            q = render([levels[min(i, len(levels) - 1)]], camera(c, c + np.array([math.cos(pitch) * 0.77, -math.cos(pitch) * 0.64, math.sin(pitch)]) * dist, fov=2 * math.atan(math.tan(0.35) * px[1] / 1080), cam=cam), px, 32)
            q = q.repeat(4, 0).repeat(4, 1); letters(q, f'_{i} from {dist} m, pixels of a screen 1080 high', 8, H - 34); cells.append(q)
        rows.append(np.concatenate(cells, 1))
        for o in levels + [man]: bpy.data.objects.remove(o)
    from .finish import picture
    picture(out, np.concatenate(rows[::-1], 0))
    print('sheet', out)
