"""The levels of every vehicle in the list, checked as finish() will check them, without baking anything (a second or two each):
tools/assets/blender tools/assets/allies/far.py [T34 Mk6 ...]   prints a line for each and what would be refused.
Run it after a change of kit.py, gear.py or a quota, before the long run.
Another family can use look() on its own collections, just before it calls finish(): see its text."""
import sys, os, importlib; H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [p for p in (H, os.path.join(H, '..')) if p not in sys.path]
import bpy, numpy as np, io, contextlib
import common; finish, parts = sys.modules['common.finish'], sys.modules['common.parts']      # common.finish itself is the function


def look(collection, kind=None):
    """collection: as given to finish(), with its child collections NAME_0 to NAME_3. Prints one line; returns what finish() would refuse.
    Levels that are not there are left out: finish() reduces those itself."""
    bpy.context.view_layer.update(); raws, kind = [], kind or collection.get('kind', 'vehicle'); levels = parts.levels_of(collection)
    for i in range(4):
        if i not in levels: break
        p = []
        for o in levels[i]:
            if o.get('bake_only') or o.hide_render and i == 0: continue
            me = o.data; me.calc_loop_triangles(); v = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get('co', v)
            t = np.empty(len(me.loop_triangles) * 3, np.int32); me.loop_triangles.foreach_get('vertices', t); m = np.array(o.matrix_world)
            p.append((v.reshape(-1, 3) @ m[:3, :3].T + m[:3, 3])[t])
        p = np.concatenate(p).astype(np.float32); g = np.cross(p[1::3] - p[::3], p[2::3] - p[::3])
        raws.append({'p': p, 'n': np.repeat(g / np.maximum(np.linalg.norm(g, axis=1, keepdims=True), 1e-9), 3, 0)})
    m = {**{k: collection[k] for k in ('aside', 'thin') if k in collection}, 'name': collection.name, 'kind': kind, 'lo': np.min([r['p'].min(0) for r in raws], 0), 'hi': np.max([r['p'].max(0) for r in raws], 0), 'levels': [{} for _ in raws]}
    told, n = io.StringIO(), len(finish.problems)
    with contextlib.redirect_stdout(told): finish.check(m, raws)
    bad = finish.problems[n:]; del finish.problems[n:]
    print(f'FAR {collection.name:12}', '/'.join(str(len(r['p']) // 3) for r in raws), ' '.join(f"{min(l['fit']):.0%}" for l in m['levels'][1:]), 'BAD ' + '; '.join(bad) if bad else 'ok', flush=True)
    return bad


def run(folder):
    """every line of a family's list whose script has make() and gives a Model of kit.py"""
    import sheet
    only, poor = [a for a in sheet.args() if a and a[0] != '-'], 0
    for line in open(os.path.join(folder, 'list')):
        w = line.split('#')[0].split()
        if not w or 'def make(' not in open(os.path.join(folder, w[0])).read(): continue        # those made with another family's kit are checked when they are made
        bpy.ops.wm.read_factory_settings(use_empty=True); told = io.StringIO()
        with contextlib.redirect_stdout(told): M = importlib.import_module(w[0][:-3]).make(*w[1:]); root = M.build() if not only or M.name in only else None
        if root: poor += bool(look(root))
    print('FAR', poor, 'to mend'); sys.exit(poor > 0)


if __name__ == '__main__': run(H)
