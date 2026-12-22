"""The levels of every vehicle in the list, counted and compared with the near one, without baking anything (seconds each):
tools/assets/blender tools/assets/allies/far.py [T34 Mk6 ...]   prints a line for each and what finish() would refuse for its shape.
Run it after a change of kit.py, gear.py or a quota, before the long run."""
import sys, os, importlib; H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H, os.path.join(H, '..')]
import bpy, numpy as np, io, contextlib
import common, sheet; finish, parts = sys.modules['common.finish'], sys.modules['common.parts']      # common.finish itself is the function

only, poor = [a for a in sheet.args() if a and a[0] != '-'], 0
for line in open(os.path.join(H, 'list')):
    w = line.split('#')[0].split()
    if not w: continue
    bpy.ops.wm.read_factory_settings(use_empty=True); told = io.StringIO()
    with contextlib.redirect_stdout(told): M = importlib.import_module(w[0][:-3]).make(*w[1:]); root = M.build() if not only or M.name in only else None
    if not root: continue
    bpy.context.view_layer.update(); raws = []
    for i in range(4):
        p = []
        for o in M.levels[i].objects:
            if o.type != 'MESH' or o.get('bake_only'): continue
            me = o.data; me.calc_loop_triangles(); v = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get('co', v)
            t = np.empty(len(me.loop_triangles) * 3, np.int32); me.loop_triangles.foreach_get('vertices', t); m = np.array(o.matrix_world)
            p.append((v.reshape(-1, 3) @ m[:3, :3].T + m[:3, 3])[t])
        raws.append(np.concatenate(p).astype(np.float32))
    lo, hi = np.min([r.min(0) for r in raws], 0), np.max([r.max(0) for r in raws], 0); whole = [finish.silhouette(raws[0], a, lo, (hi - lo).max()) for a in range(3)]; bad, fits = [], []
    for i, r in enumerate(raws):
        n = len(r) // 3
        if n > parts.LIMITS['vehicle'][i]: bad.append(f'_{i}: {n} triangles')
        if i < 2 and (x := finish.inside_out(r)) > .01: bad.append(f'_{i}: {x:.0%} inside out')
        if i:
            fit = [min((a & finish.wider(b)).sum() / max(1, a.sum()), (b & finish.wider(a)).sum() / max(1, b.sum())) for a, b in ((s, finish.silhouette(r, k, lo, (hi - lo).max())) for k, s in enumerate(whole))]
            fits.append(min(fit))
            if min(fit) < (0, .94, .87, .72)[i]: bad.append(f'_{i}: outline ' + ' '.join(f'{f:.0%}' for f in fit))
    if bad: poor += 1
    print(f'FAR {M.name:12}', '/'.join(str(len(r) // 3) for r in raws), ' '.join(f'{f:.0%}' for f in fits), 'BAD ' + '; '.join(bad) if bad else 'ok', flush=True)
print('FAR', poor, 'to mend'); sys.exit(poor > 0)
