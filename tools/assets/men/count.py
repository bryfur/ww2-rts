"""Triangles by part: blender count.py -- LOOK"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import body, gear, arms, dress, kit
for name in sys.argv[sys.argv.index('--') + 1:]:
    for q in range(4):
        tally, stack = {}, []
        def wrap(mod, fn):
            f = getattr(mod, fn)
            def g(m, *a, **k):
                if not isinstance(m, kit.Mesh) or stack:
                    return f(m, *a, **k)
                n = m.triangles(); stack.append(1); r = f(m, *a, **k); stack.pop()
                tag = fn if fn != 'hang' else 'hang ' + str([round(x) if isinstance(x, (int, float)) else '' for x in a[1:2]])
                tally[tag] = tally.get(tag, 0) + m.triangles() - n
                return r
            return f, g
        old = []
        for mod in (body, gear):
            for fn in list(vars(mod)):
                if callable(getattr(mod, fn)) and getattr(getattr(mod, fn), '__module__', '') == mod.__name__ and fn not in ('surf', 'torso_w', 'girth'):
                    f, g = wrap(mod, fn); old.append((mod, fn, f)); setattr(mod, fn, g)
        m = dress.LOOKS[name](q)
        print(name, q, m.triangles(), tally, 'rest (weapon)', m.triangles() - sum(tally.values()))
        for mod, fn, f in old: setattr(mod, fn, f)
