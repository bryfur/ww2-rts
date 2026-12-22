"""Pz39: the Swiss Panzerwagen 39 (CKD's LTL-H), a sister of the LT vz. 38 with a smaller turret and a 24 mm gun beside two machine guns.
Made with the vehicle of ../axis/panzer_t.py: its hull and running gear as they are (the Swiss tank was some 10 cm shorter and narrower: left out), the turret 8 per cent smaller, the barrel longer and thinner.
All from memory of photographs; the paint, one coat of grey green, is ours. No mark: the white cross in red would be right and is left to who draws marks.
  tools/assets/blender tools/assets/allies/pz39.py Pz39 [look]"""
import sys, os; A = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'axis'); sys.path.insert(0, A); sys.path.insert(1, os.path.join(A, '..'))
import kit, paint, panzer_t, common

paint.SCHEMES['swiss1939'] = dict(c=((.335, .365, .320), (0, 0, 0), (0, 0, 0)), share=(0, 0), size=2, soft=.1)
turret = panzer_t.t_turret
CLASS = kit.Part


def smaller(v, TX, Z, base, roof, H, cup, cr, ch, gz, reach, make_):
    k = .92; turret(v, TX, Z, [(x * k, y * k) for x, y in base], [(x * k, y * k) for x, y in roof], H * .96, (cup[0] * k, cup[1] * k), cr, ch, gz, reach, make_)
    b = v.parts['barrel']; x0 = b.pivot.x; y0 = b.pivot.y; z0 = b.pivot.z
    for h in b.heap.values(): h['verts'] = [kit.Vector((x0 + (q.x - x0) * 1.10, y0 + (q.y - y0) * .72, z0 + (q.z - z0) * .72)) for q in h['verts']]


def build(v):
    cross = CLASS.cross; panzer_t.t_turret = smaller; CLASS.cross = lambda *a, **k: None                       # without the German crosses
    try: panzer_t.t38(v)
    finally: panzer_t.t_turret = turret; CLASS.cross = cross
    v.places[:] = [p for p in v.places if not p[0].startswith('number_')]


if __name__ == '__main__':
    real = common.finish; common.finish = lambda top, family='', **k: real(top, family='allies', **k)
    kit.make('Pz39', build, 'swiss1939', (2.2, 4.1, .9), out='out/assets/allies')
