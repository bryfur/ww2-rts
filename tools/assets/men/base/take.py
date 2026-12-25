"""Takes what we use out of a checkout of MakeHuman and keeps it beside this file as body.npz: the base mesh hm08, the shapes it can be moulded
into, and which bone holds which part of it.    python3 take.py MAKEHUMAN/makehuman/data
Its assets are CC0 1.0 (LICENSE.md, part C and D, and LICENSE.ASSETS.md in github.com/makehumancommunity/makehuman, read on 24 December 2026 at
commit a8bc2d54ff0a); no line of its program is used here, only the data, which this script reads by itself.
Kept in metres, x forward, y left, z up."""
import glob, json, os, re, sys
import numpy as np

root = sys.argv[1]
here = os.path.dirname(os.path.abspath(__file__))
turn = lambda a: np.asarray(a, np.float64)[:, [2, 0, 1]] * 0.1

v, vt, faces, uvs, group, groups, cur = [], [], [], [], [], [], 0
for line in open(f'{root}/3dobjs/base.obj'):
    w = line.split()
    if not w: continue
    if w[0] == 'v': v.append([float(x) for x in w[1:4]])
    elif w[0] == 'vt': vt.append([float(x) for x in w[1:3]])
    elif w[0] == 'g':
        if w[1] not in groups: groups.append(w[1])
        cur = groups.index(w[1])
    elif w[0] == 'f':
        q = [x.split('/') for x in w[1:]]
        a = [int(x[0]) - 1 for x in q]
        t = [int(x[1]) - 1 for x in q] if len(q[0]) > 1 and q[0][1] else [0] * len(q)
        if groups[cur].startswith('joint'): continue
        faces.append(a if len(a) == 4 else a + [a[2]]), uvs.append(t if len(t) == 4 else t + [t[2]]), group.append(cur)
v = turn(v)
rig = json.load(open(f'{root}/rigs/default.mhskel'))
bones = sorted(rig['bones'])
where = {b: (rig['joints'][rig['bones'][b]['head']], rig['joints'][rig['bones'][b]['tail']]) for b in bones}
sheet = json.load(open(f'{root}/rigs/default_weights.mhw'))['weights']
hold = [(bones.index(b), i, w) for b, l in sheet.items() for i, w in l]

want = re.compile(r'macrodetails/(african|asian|caucasian)-(fe)?male-(young|old|child)|macrodetails/universal-male-(young|old)-|macrodetails/universal-female-(young|old)-averagemuscle|macrodetails/universal-(fe)?male-child-averagemuscle'
                  r'|macrodetails/proportions/(fe)?male-(young|old)-averagemuscle-averageweight'
                  r'|^(head|nose|chin|cheek|forehead|mouth|eyebrows|neck|eyes)/|^ears/.*(scale|wing|lobe)|^expression/units/caucasian/|^torso/torso-(scale-horiz|vshape)|^stomach/stomach-tone|^breast/female-(young|old)-averagemuscle-averageweight-averagecup-averagefirm')
names, at, first, d = [], [], [0], []
for f in sorted(glob.glob(f'{root}/targets/**/*.target', recursive=True)):
    name = os.path.relpath(f, f'{root}/targets')[:-7]
    if not want.search(name): continue
    r = [l.split() for l in open(f) if l.strip() and l[0] != '#']
    r = [(int(q[0]), *map(float, q[1:4])) for q in r if int(q[0]) < 19158]
    if not r: continue
    r = np.array(r)
    names.append(name), at.append(r[:, 0].astype(np.uint16)), d.append(np.round(turn(r[:, 1:]) * 1e5).astype(np.int16)), first.append(first[-1] + len(r))      # hundredths of a millimetre
np.savez_compressed(f'{here}/body.npz', v=v.astype(np.float32), uv=np.array(vt, np.float32), f=np.array(faces, np.uint16), fuv=np.array(uvs, np.uint16), group=np.array(group, np.uint8), groups=np.array(groups),
                    bones=np.array(bones), joints=np.array(json.dumps(where)), hold_b=np.array([h[0] for h in hold], np.uint8), hold_v=np.array([h[1] for h in hold], np.uint16), hold_w=np.array([h[2] for h in hold], np.float16),
                    names=np.array(names), first=np.array(first), at=np.concatenate(at), d=np.concatenate(d))
print(len(v), 'places,', len(faces), 'faces,', len(names), 'shapes,', os.path.getsize(f'{here}/body.npz') / 1e6, 'MB')
